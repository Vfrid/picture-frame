-- Album activity is shared by every frame member. Existing edit history is unknown.
begin;
alter table public.albums add column if not exists updated_at timestamptz;
-- Set a default only after adding the column: preserve NULL for historical albums.
alter table public.albums alter column updated_at set default now();

create or replace function public.stamp_album_update()
returns trigger language plpgsql security invoker set search_path = pg_catalog, public as $$
begin
  new.updated_at := clock_timestamp();
  return new;
end;
$$;
drop trigger if exists album_update_stamp on public.albums;
create trigger album_update_stamp before insert or update on public.albums
for each row execute function public.stamp_album_update();

create or replace function public.touch_photo_album()
returns trigger language plpgsql security invoker set search_path = pg_catalog, public as $$
begin
  if TG_OP = 'UPDATE' then
    if new.album_id is not distinct from old.album_id
       and new.name is not distinct from old.name
       and new.position is not distinct from old.position
       and new.object_key is not distinct from old.object_key then
      return null;
    end if;
  end if;
  if TG_OP in ('DELETE', 'UPDATE') then
    update public.albums set updated_at = clock_timestamp() where id = old.album_id;
  end if;
  if TG_OP = 'INSERT' then
    update public.albums set updated_at = clock_timestamp() where id = new.album_id;
  elsif TG_OP = 'UPDATE' and new.album_id is distinct from old.album_id then
    update public.albums set updated_at = clock_timestamp() where id = new.album_id;
  end if;
  return null;
end;
$$;
drop trigger if exists photo_album_activity on public.photos;
create trigger photo_album_activity after insert or update or delete on public.photos
for each row execute function public.touch_photo_album();

revoke all on function public.stamp_album_update() from public, anon, authenticated;
revoke all on function public.touch_photo_album() from public, anon, authenticated;
grant execute on function public.stamp_album_update(), public.touch_photo_album() to service_role;
commit;
