# Display-only photo frame and to-do lists

This update is for the non-touch Waveshare ESP32-S3-LCD-7, 800x480.

1. Copy these files into your existing AlbumPhotoFrame sketch and keep config.h.
2. Keep ArduinoJson version 7 and your other working libraries installed.
3. Keep your working Huge APP, 16MB flash, OPI PSRAM and port settings.
4. Upload and press RESET.

On the website, use Modes to choose Photo Album or To-do List. Home opens the
selected mode. Create or select a named list, then choose Display this list.
Check/uncheck items on the website; the frame fetches saved changes about every
five seconds while online. List and mode selection also happen on the website.

The screen is display-only. It does not initialize a touch controller or show
touch warnings or navigation buttons. Longer lists show four tasks per page and
automatically advance every 12 seconds, looping back to the beginning. Page
rotation continues with the last fetched list during a short network outage.

The smooth fonts and 48-pixel blank border on all sides are retained.
Saved Wi-Fi and the RESET-twice phone setup remain available.

No buttons, extra wiring, touchscreen or new libraries are needed for this update.
