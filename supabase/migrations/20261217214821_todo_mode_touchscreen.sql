begin;
create table public.todo_lists (
 id uuid primary key default gen_random_uuid(),
 name text not null check(length(trim(name)) between 1 and 100),
 created_at timestamptz not null default now(),
 updated_at timestamptz not null default now()
);
create table public.todo_items (
 id uuid primary key default gen_random_uuid(),
 list_id uuid not null references public.todo_lists(id) on delete cascade,
 text text not null check(length(trim(text)) between 1 and 100),
 done boolean not null default false,
 position bigint not null default 0,
 created_at timestamptz not null default now(),
 updated_at timestamptz not null default now()
);
create index todo_items_list_position on public.todo_items(list_id,position,id);
alter table public.todo_lists enable row level security;
alter table public.todo_items enable row level security;
revoke all on public.todo_lists,public.todo_items from anon,authenticated;
grant all on public.todo_lists,public.todo_items to service_role;
alter table public.settings add column mode text not null default 'photo' check(mode in ('photo','todo'));
alter table public.settings add column active_list_id uuid references public.todo_lists(id) on delete set null;
alter table public.device_status add column firmware_version text;
alter table public.device_status add column touch_ready boolean;
create trigger todo_list_timestamp before insert or update on public.todo_lists
for each row execute function public.stamp_album_update();
create trigger todo_item_timestamp before insert or update on public.todo_items
for each row execute function public.stamp_album_update();

create function public.touch_todo_list() returns trigger
language plpgsql security invoker set search_path=pg_catalog,public as $$
begin
 if TG_OP in ('UPDATE','DELETE') then
  update public.todo_lists set updated_at=clock_timestamp() where id=old.list_id;
 end if;
 if TG_OP='INSERT' then
  update public.todo_lists set updated_at=clock_timestamp() where id=new.list_id;
 elsif TG_OP='UPDATE' and new.list_id is distinct from old.list_id then
  update public.todo_lists set updated_at=clock_timestamp() where id=new.list_id;
 end if;
 return null;
end;
$$;
create trigger todo_item_activity after insert or update or delete on public.todo_items
for each row execute function public.touch_todo_list();

-- Serialize additions per list and cap payloads so the frame can load every item.
create function public.add_todo_item(p_list_id uuid,p_text text) returns uuid
language plpgsql security invoker set search_path=pg_catalog,public as $$
declare item_id uuid:=gen_random_uuid(); next_position bigint;
begin
 perform 1 from public.todo_lists where id=p_list_id for update;
 if not found then raise exception 'List not found'; end if;
 if (select count(*) from public.todo_items where list_id=p_list_id)>=100 then
  raise exception 'A list can contain up to 100 tasks';
 end if;
 select coalesce(max(position),0)+1 into next_position from public.todo_items where list_id=p_list_id;
 insert into public.todo_items(id,list_id,text,position) values(item_id,p_list_id,p_text,next_position);
 return item_id;
end;
$$;
revoke all on function public.touch_todo_list(),public.add_todo_item(uuid,text) from public,anon,authenticated;
grant execute on function public.touch_todo_list(),public.add_todo_item(uuid,text) to service_role;
create function public.limit_todo_lists() returns trigger
language plpgsql security invoker set search_path=pg_catalog,public as $$
begin
 perform 1 from public.settings where id=1 for update;
 if (select count(*) from public.todo_lists)>=64 then raise exception 'You can have up to 64 lists'; end if;
 return new;
end;
$$;
create trigger todo_list_limit before insert on public.todo_lists
for each row execute function public.limit_todo_lists();

-- Lock settings and the item together: a delayed device tap cannot edit an old
-- list after another user switches the frame's list or mode.
create function public.set_frame_todo_item(p_item_id uuid,p_list_id uuid,p_done boolean,p_revision timestamptz)
returns jsonb language plpgsql security invoker set search_path=pg_catalog,public as $$
declare state public.settings; result public.todo_items;
begin
 select * into state from public.settings where id=1 for update;
 if state.mode<>'todo' or state.active_list_id is distinct from p_list_id then return null; end if;
 update public.todo_items set done=p_done
 where id=p_item_id and list_id=p_list_id and updated_at=p_revision returning * into result;
 if not found then return null; end if;
 return to_jsonb(result);
end;
$$;
revoke all on function public.limit_todo_lists(),public.set_frame_todo_item(uuid,uuid,boolean,timestamptz) from public,anon,authenticated;
grant execute on function public.limit_todo_lists(),public.set_frame_todo_item(uuid,uuid,boolean,timestamptz) to service_role;
commit;
