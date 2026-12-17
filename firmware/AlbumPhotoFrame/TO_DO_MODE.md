# Photo albums and touchscreen to-do lists

Upload this update once to add to-do lists. Your current photo albums and saved
Wi-Fi remain available. No extra physical buttons are needed on the touch model.

1. Unzip this folder and copy its files into your existing AlbumPhotoFrame sketch.
   Keep your existing private **config.h**. The generic update ZIP does not contain it.
2. In Arduino Library Manager, install **ArduinoJson by Benoit Blanchon, version 7**.
   Keep your existing JPEGDEC, WiFiManager, ESP32_Display_Panel and other working
   display libraries installed. No LVGL library is needed for this update.
3. Keep your working ESP32S3 Dev Module settings, including **Huge APP (3MB No OTA)**,
   **16MB flash**, **OPI PSRAM**, **QIO 80MHz** and your working USB/port settings.
4. Upload AlbumPhotoFrame.ino, then press RESET. Saved Wi-Fi reconnects normally.
5. On the website, open **To-do lists**, create/name a list and add tasks. Press
   **Display this list** to put it on the frame.

## On the frame

- Tap a task row or its checkbox to check/uncheck it. A check mark appears after
  the server confirms the save. Holding a finger down does not toggle repeatedly.
- PREV LIST / NEXT LIST change the shared active list, also visible on the website.
- PREV PAGE / NEXT PAGE move through the current list, five tasks at a time.
- Website and frame changes sync every five seconds while connected. The website's
  album/status panel also refreshes on its normal background interval.
- To return to photos, use Modes > Photo Album > Show photos on frame, or open an
  album and press Display this album. There is no physical wiring change.

## Connection and shared edits

Tasks, check marks and list names are saved on the server, shared by both users.
Network requests run separately from touch handling. During an outage the current
list stays visible and local page navigation works; checking items requires a
connection. Changes are not silently queued while offline. A task changed by
someone else is refreshed before another tap is accepted.

The RESET-twice Wi-Fi setup remains available. BOOT/GPIO0 is an LCD data pin on
this board, so this firmware never uses it for task controls.

## Touchscreen compatibility

This is for the **Waveshare ESP32-S3-Touch-LCD-7, 800x480, GT911**. There is also a
non-touch ESP32-S3-LCD-7 variant; software cannot add touch to that version.
The GT911 is probed at 0x5D and 0x14 on SDA8/SCL9. The driver leaves the LCD and
USB IO-expander outputs unchanged to preserve the working display configuration.
Check Serial Monitor at 115200 for "GT911 touch ready". If it is not detected,
verify the touch version and touch ribbon connection, then power-cycle the board.
The website's Frame software section also reports whether touch was detected.

Limits: 64 named lists, 100 tasks per list, 100 characters per name/task. The
compact built-in frame font displays uppercase English letters, numbers and basic
punctuation; unsupported characters show a question mark. Website text keeps its
original case and characters. Task text wraps onto two lines on the frame.

The API and database paths are covered by automated checks, and the actual screen
renderer and touch edge logic have host checks. Arduino compilation and GT911
operation still need verification on the physical board.
