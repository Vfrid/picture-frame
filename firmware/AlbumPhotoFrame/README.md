# AlbumPhotoFrame

This private setup download connects your Waveshare 800 x 480 frame to your albums.
Keep config.h private: it contains your frame access key. Do not upload it to GitHub.

1. Unzip and open AlbumPhotoFrame.ino. Keep all included files together.
2. In config.h, enter your 2.4 GHz Wi-Fi name and password between the quotation marks.
   Leave PHOTO_URL and FRAME_TOKEN as supplied.
3. Keep JPEGDEC by Larry Bank and your existing display libraries installed.
4. Keep your working settings: ESP32S3 Dev Module, 16MB flash, OPI PSRAM,
   QIO 80MHz, USB CDC On Boot Disabled, same UART1 USB-C port.
5. Upload, then press RESET. If Connecting stalls, hold BOOT, press/release RESET,
   then release BOOT. Check the serial port if it changes.
6. Open Serial Monitor at 115200 baud for progress.
7. Create an album in the website, add photos, and select Display this album.

No microSD is needed. Checks the private photo feed every 15 seconds. The photo
changes at the duration chosen on the website. Photos loop in gallery order.
The clock must synchronize over NTP before HTTPS works.
If the frame is offline it retains the last image while powered; after a restart
it needs Wi-Fi to download a photo. SD caching is a future update.

HTTP 404: choose a nonempty album. HTTP 401/403: download a fresh setup package
from your website. If missing JPEGDEC.h, install JPEGDEC by Larry Bank.

Display setup and JPEG decoding follow the successful WiFiPhotoFrame test. The
frame authorization header and album feed are new and need testing on your board.

Photo changes now use an instant switch between complete driver frame buffers.
There is no fade or animation and no extra old-photo allocation. Copying into the
inactive buffer is split into short bursts with scheduler yields. Native VSYNC
fences prevent early reuse of a previous scan buffer.
If synchronization times out, further display writes stop until RESET.
Fixed lines that persist across images may have a separate panel/timing cause.
This firmware change requires compilation and testing on the actual board.

The RGB pixel clock is 12 MHz. The frame owner verified that reducing it from
16 MHz stopped the occasional top-edge strip wrapping to the bottom. Preserve
this setting together with the instant-switch display update.
