create table public.frame_members (user_id uuid primary key references auth.users(id) on delete cascade);
create table public.albums (id uuid primary key default gen_random_uuid(), name text not null, created_at timestamptz not null default now());
create table public.photos (id uuid primary key default gen_random_uuid(), album_id uuid not null references public.albums(id) on delete cascade, name text not null, object_key text not null, position bigint not null default 0, created_at timestamptz not null default now());
create index photos_album_position on public.photos(album_id,position);
create table public.settings (id integer primary key check(id=1), active_album_id uuid references public.albums(id) on delete set null, interval_seconds integer not null default 300);
insert into public.settings(id) values(1);
create table public.device_status (id integer primary key check(id=1), last_seen timestamptz not null, photo_id uuid);
alter table public.frame_members enable row level security;
alter table public.albums enable row level security;
alter table public.photos enable row level security;
alter table public.settings enable row level security;
alter table public.device_status enable row level security;
-- No browser-facing policies: the function checks membership and uses its server-only role.
revoke all on public.frame_members,public.albums,public.photos,public.settings,public.device_status from anon,authenticated;
grant all on public.frame_members,public.albums,public.photos,public.settings,public.device_status to service_role;
insert into storage.buckets(id,name,public,file_size_limit,allowed_mime_types) values('frame-photos','frame-photos',false,1048576,array['image/jpeg']);

create function public.reorder_photo(p_photo_id uuid,p_direction integer) returns void
language plpgsql security invoker set search_path=public as $$
declare aid uuid; ids uuid[]; i integer; j integer; tmp uuid;
begin
 if p_direction not in (-1,1) then raise exception 'Invalid direction'; end if;
 select album_id into aid from public.photos where id=p_photo_id;
 if aid is null then raise exception 'Photo not found'; end if;
 perform 1 from public.photos where album_id=aid for update;
 select array_agg(id order by position,id) into ids from public.photos where album_id=aid;
 i:=array_position(ids,p_photo_id);j:=i+p_direction;
 if j>=1 and j<=array_length(ids,1) then
  tmp:=ids[i];ids[i]:=ids[j];ids[j]:=tmp;
  update public.photos p set position=u.n from unnest(ids) with ordinality as u(id,n) where p.id=u.id;
 end if;
end;
$$;
revoke all on function public.reorder_photo(uuid,integer) from public,anon,authenticated;
grant execute on function public.reorder_photo(uuid,integer) to service_role;
