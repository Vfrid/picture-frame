# Set up your free website

Use your own GitHub and Supabase accounts. Keep Supabase on the **Free** plan.
This setup does not use Cloudflare, paid hosting, or ChatGPT sign-in.

## 1. Put all the source on GitHub

Create a public GitHub repository named picture-frame (or reuse picture-frame-test).
Upload the extracted project CONTENTS to its root, including .github and docs/.nojekyll.
Do not upload the ZIP itself as a single file. Do not upload any personalized
firmware config.h, Wi-Fi password, Supabase service-role key, or frame token.

GitHub Pages is free for public repositories. Only source code and the empty login
page are public; private photos and albums are protected by the backend.

In repository Settings > Pages, choose Deploy from a branch, branch main, folder
/docs, then Save. Use the actual website URL GitHub shows after publishing.
For a repository named picture-frame under Vfrid, it is normally
https://vfrid.github.io/picture-frame/ .

After this, editing and committing docs/index.html, docs/style.css or docs/app.js
updates the website. GitHub Pages may take a few minutes to deploy.

## 2. Create your free Supabase project

Go to https://supabase.com/ and create/sign in to your own account. Create a project
in a Free organization. Choose a database password and save it privately. Do not
send it in chat or commit it. Keep all resources for this frame in this project.

Use the SQL Editor to run the complete contents of
supabase/migrations/202612160001_frame.sql ONCE. This creates the album tables,
private storage bucket and the member allowlist. Do not rerun this initial file
against an existing populated project; use a later migration for later changes.

## 3. Make your own website login

In Supabase Authentication > Users, create your own email/password user directly
in the dashboard. Use a strong unique password. If a confirmation option is offered,
mark this dashboard-created user as confirmed. This is the website login, separate
from the password for your Supabase dashboard or database.

Copy the new user's UUID (not the email address), then run this in SQL Editor,
replacing the placeholder with that UUID:

```sql
insert into public.frame_members(user_id)
values ('YOUR_USER_UUID');
```

Disable public new-user signups in Authentication settings. The website has no
signup form. Don't add or invite your recipient yet. When the gift is ready,
create his account and add its UUID to frame_members in the same way. Do not put
his credentials in this repository.

If you need to reset a password before adding email-delivery settings, use your
Supabase administrator dashboard. No password reset UI is included in the website.

## 4. Add public website configuration

In Supabase project settings / Connect / API Keys, find the project URL and its
publishable key (or legacy anon key). Edit docs/config.js on GitHub:

```js
window.FRAME_CONFIG = {
  supabaseUrl: "https://YOUR_PROJECT_REF.supabase.co",
  publishableKey: "YOUR_PUBLIC_PUBLISHABLE_OR_ANON_KEY"
};
```

These are public client settings and may be committed. Never use the service_role
or secret API key in this file. The backend uses its own server-only environment.

## 5. Configure and deploy the backend function

Install Node.js 24 LTS from https://nodejs.org/ if needed. Open Terminal in the
extracted project folder. Sign in to the Supabase CLI:

```bash
npx supabase@2 login
```

Generate the private frame key on your own computer:

```bash
node scripts/frame-key.mjs
```

This prints one random 64-character key in your Terminal. Copy it into Supabase
Edge Functions > Secrets as FRAME_TOKEN. Do not put the key into chat or GitHub.
You don't need to store it in a source file. Generating and setting a new key later
requires downloading and uploading fresh frame firmware.

Set SITE_ORIGIN in Supabase Edge Functions > Secrets to the origin of your GitHub
Pages site. For your normal GitHub Pages URL, use https://vfrid.github.io — no
repository path or trailing slash. This is a public origin setting, not a password.
If you use a custom domain later, update it accordingly.

Supabase supplies SUPABASE_URL, SUPABASE_ANON_KEY and SUPABASE_SERVICE_ROLE_KEY to
functions automatically. Keep the service-role key out of the browser and GitHub.

Run the tests, generate the firmware module and deploy:

```bash
npm test
npx supabase@2 functions deploy frame-api --project-ref YOUR_PROJECT_REF --no-verify-jwt
```

The platform JWT precheck is disabled because the frame uses a device token rather
than a user JWT. The function itself still checks EVERY request: frame reads need
the private frame token; management needs a verified user JWT AND membership in
frame_members. Do not remove those checks from app.js.

## 6. Test the website and connect your frame

1. Open your GitHub Pages website and sign in using the email/password from step 3.
2. Create an album and add a few photos. They convert automatically to baseline JPEG.
3. Click Connect your frame > Download frame software.
4. Unzip the download and open AlbumPhotoFrame.ino in Arduino.
5. In config.h, enter your 2.4 GHz Wi-Fi name/password. Keep PHOTO_URL and FRAME_TOKEN
   as supplied. This personalized config.h must stay private.
6. Keep JPEGDEC by Larry Bank and your existing display libraries installed.
   Also install WiFiManager by tzapu, version 2.0.17 or newer, for phone Wi-Fi setup.
7. Keep your working board settings: ESP32S3 Dev Module, 16MB flash, OPI PSRAM,
   QIO 80MHz, USB CDC On Boot Disabled, and your working UART1 port.
8. Upload, then press RESET. If Connecting stalls, hold BOOT, press/release RESET,
   then release BOOT. Open Serial Monitor at 115200 baud for progress.

The first album becomes active automatically. Later, Display this album changes
which album the frame uses. The frame checks about every 15 seconds and defaults
to five minutes per photo. Shorter photo durations use more free-plan bandwidth.
No microSD is needed for this stage.

## Optional: deploy backend edits from GitHub

Frontend edits publish automatically through Pages. Backend edits need a separate
function deployment; the included Deploy photo backend workflow is MANUAL to avoid
changing your backend on an ordinary website text edit.

Add SUPABASE_ACCESS_TOKEN and SUPABASE_PROJECT_REF to repository Settings > Secrets
and variables > Actions. Create the access token in your Supabase account settings;
never put it in source. These are for backend deployment only. Then choose Actions >
Deploy photo backend > Run workflow after editing backend or firmware source.
Database schema changes must be reviewed and applied separately using SQL Editor
or the Supabase migration tools. Keep existing applied migrations unchanged.

## Troubleshooting

- Login says configure first: edit docs/config.js and wait for Pages to publish.
- Invalid email/password: use the WEBSITE account created in Authentication > Users,
  not your Supabase dashboard login or database password.
- Account not added: add that Auth user's UUID to public.frame_members.
- A request is blocked by CORS: check SITE_ORIGIN matches location.origin exactly.
- Backend not found: deploy frame-api and check its name and project reference.
- Frame HTTP 401: check verify_jwt is false and FRAME_TOKEN exists; download a fresh
  software package from your site. The application still validates its own tokens.
- Frame HTTP 404: choose an album containing at least one photo.
- No preview: check the bucket remains PRIVATE and the SQL setup was applied.
  Do not make the bucket public as a workaround.
- Free project paused: restore it from the Supabase dashboard. The device cannot
  download new photos until its backend resumes.

## Official documentation

https://docs.github.com/en/pages/getting-started-with-github-pages/creating-a-github-pages-site
https://supabase.com/pricing
https://supabase.com/docs/guides/functions/auth
https://supabase.com/docs/guides/functions/secrets
https://supabase.com/docs/guides/functions/deploy

## Gift recipient Wi-Fi setup

The latest firmware supports Wi-Fi changes from a phone. At a new home, wait up to
30 seconds for the on-screen setup card. Join the password-protected FRAMESETUP-XXXX
network using the password displayed, open http://192.168.4.1, and choose Configure
WiFi to enter the home's 2.4 GHz credentials. The frame saves them and restarts.
To force setup, press RESET, wait about one second, then press RESET again.
No account is invited or emailed by the Wi-Fi setup process. Website membership
is separate and can still be added when the gift is ready.
