# Our Frame

Private photo albums for your Waveshare ESP32-S3 800 × 480 picture frame.

**Your code on GitHub. Your website on GitHub Pages. Your private backend in your
own Supabase Free project. Email/password sign-in; no ChatGPT sign-in. No captions.**

All editable website, backend and Arduino source is included. Uploaded photos
are private Supabase Storage objects, not files committed to the public repository.
Read **SETUP.md** for the setup steps. No paid plan or domain is required for this
configuration while usage stays within the services' free allowances.

## Edit your website

| File | What it controls |
| --- | --- |
| docs/index.html | Layout, text, login form and album controls |
| docs/style.css | Colors, typography and responsive layout |
| docs/app.js | Albums, uploads, image conversion and frame settings |
| docs/auth.js | Email/password sessions and refresh |
| docs/config.js | Your public Supabase URL and publishable/anon key |
| supabase/functions/frame-api/app.js | Private upload and frame API |
| supabase/migrations/202612160001_frame.sql | Database schema and private access configuration |
| firmware/AlbumPhotoFrame/ | All editable Arduino and display source |

Once GitHub Pages is configured to publish the docs folder on main, committing a
website edit updates your live website. No build is required for frontend edits.
If you edit firmware, run npm run build, redeploy the backend function and download
new software from the site; then upload it to the physical frame. Normal album,
photo and duration changes reach the running frame without another Arduino upload.

## Phone Wi-Fi setup

The firmware now supports password-protected phone setup using WiFiManager by tzapu
(install version 2.0.17 or newer in Arduino). At a new home, an on-screen card shows
FRAMESETUP-XXXX, its setup password and http://192.168.4.1. Select the home network
there; the frame saves it locally and restarts into the existing albums.
To request setup manually, press RESET, wait about one second, then RESET again.
See firmware/AlbumPhotoFrame/README.md for installation and recovery details.
The display's 12 MHz clock and instant changes are preserved.

## Privacy and gift setup

Create only your own sign-in initially. The backend validates every user session
and checks an explicit member allowlist. Add your recipient's account only when
you're ready. A valid account outside that allowlist cannot access the frame.
The frame has a separate random read-only token. Keep it, your Wi-Fi password and
all service-role keys off GitHub. Public project URLs and publishable keys are
safe to commit; server-only service_role keys are not.

The database tables deny direct anonymous/authenticated browser access. The API
uses its server-only Supabase role after verifying membership. Storage is private;
browser previews use one-hour signed URLs. Anyone with such a preview URL can view
that particular photo until it expires, so avoid sharing those links.

## Free-plan limits

Checked 2026-12-16: Supabase Free includes 1 GB file storage, 5 GB uncached egress,
5 GB cached egress and 500,000 function calls/month. Free projects may pause after
a week of inactivity. See https://supabase.com/pricing for current limits.

The frame polls every 15 seconds: about 172,800 function calls per 30 days for one
continuously powered frame. The default photo duration is five minutes, with
conditional requests to avoid downloading unchanged photos. Fast slideshows,
large albums and repeated uploads use more bandwidth. Review the Usage dashboard;
free hosting is quota-limited and is not an uptime guarantee. No billing method or
paid upgrade is configured by this project.

No microSD is needed yet. While powered, the frame retains its last image if the
network fails. After a power cycle it needs Wi-Fi again; offline SD caching is
not implemented in this version.

## Development and tests

Node.js 24 is recommended. npm test uses Node's test runner and requires no npm
packages. Tests cover authentication/membership, CORS, frame-key separation,
album/photo CRUD, ordering, JPEG validation, generated firmware downloads and
GitHub Pages paths. Provider calls are mocked: the SQL migration and function must
still be deployed and tested in your own Supabase project. The new device endpoint
also needs an actual Arduino upload test.

Run npm run build after editing firmware. Its generated function module contains
only generic firmware source; the private frame token is added at download time.
The generated module is committed so GitHub downloads contain a deployable function.

Third-party display and certificate licenses/notices are included in the firmware
folder. JPEGDEC is installed separately through Arduino's Library Manager.
