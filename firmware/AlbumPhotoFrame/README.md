# AlbumPhotoFrame: phone Wi-Fi setup

This version keeps the 12 MHz RGB clock and synchronized instant photo switches.
It adds WiFiManager so a new owner can configure home Wi-Fi using a phone.
No microSD or computer is needed for later network changes.

## Install this update once

1. In Arduino Library Manager install WiFiManager by tzapu, version 2.0.17 or newer.
   Keep JPEGDEC and your working display libraries installed.
2. Copy these firmware files into your working AlbumPhotoFrame sketch folder.
   Replace matching files. Keep your private existing config.h in that folder;
   the generic source package does not contain or overwrite it.
3. Open AlbumPhotoFrame.ino and keep your working settings: ESP32S3 Dev Module,
   16MB flash, OPI PSRAM, QIO 80MHz, USB CDC On Boot Disabled, and your UART1 port.
4. Upload and allow up to 30 seconds for startup. Your old config.h Wi-Fi details
   remain a first-install fallback, so it should reconnect to your current network.

## Connect the frame to a new home

If the saved Wi-Fi cannot be reached at startup, the frame opens a password-protected
network named FRAMESETUP-XXXX. Its screen shows the exact name and 16-character
setup password. This is a temporary setup password, separate from the home Wi-Fi
password and from the photo website login.

1. On a phone, join FRAMESETUP-XXXX using the password shown on the frame.
2. Accept staying connected even if the phone says the network has no Internet.
3. Open http://192.168.4.1 in the phone browser if the setup page doesn't open itself.
4. Choose Configure WiFi, select the home's 2.4 GHz network, enter its password,
   and save. The frame restarts after connecting and returns to the same albums.
5. Reconnect the phone to its normal Wi-Fi afterward.

To open setup on demand: press RESET once, wait about ONE SECOND, then press
RESET again. Do not use BOOT for Wi-Fi setup; that pin is shared with the LCD.
A power interruption during the first 1.5 seconds of sketch startup can also open
setup on the next boot. A normal restart or successful phone setup keeps the
verified saved network; phone details take priority over old config.h values.

The setup form stays available after a wrong password. The firmware keeps a backup
of the last verified network. It retries the old saved network in the background
when an automatic setup portal has no phone connected, allowing router-outage
recovery. A manually requested setup portal stays open for the new configuration.
An outage while running gets 90 seconds to reconnect before setup opens.

## Startup and storage

Normal startup connects Wi-Fi before initializing the RGB display. After phone
configuration, the frame restarts once so Wi-Fi credential writes finish before
the LCD starts again. This may help cold-start alignment but needs a board test;
it is not a guarantee that every display timing/power issue is resolved.

Credentials stay in the ESP32's local flash and are not sent to the photo backend.
The existing PHOTO_URL and FRAME_TOKEN are unchanged. Keep config.h private.
Do not put Wi-Fi passwords, frame tokens or personalized config.h on GitHub.

After a network failure, a powered frame can hold its last displayed image until
setup instructions replace it. Without SD caching it still needs Wi-Fi after a
power cycle. Hotels/campus networks that need browser sign-in and enterprise Wi-Fi
are not supported by this basic home-network setup.

## Checks

Host tests compile and exercise the actual setup module against WiFiManager,
Preferences and Wi-Fi mocks: migration, saved-network priority, wrong-password
handling, network changes, reset forcing, outage recovery, phone-session protection,
timer rollover and setup-screen bounds. Existing display and backend tests also
pass. The new firmware still needs Arduino compilation and testing on your board.
WiFiManager source/API was checked against the official v2.0.17 release.

https://github.com/tzapu/WiFiManager/tree/v2.0.17
https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/preferences.html

The display and certificate licenses are included with this firmware. WiFiManager
is installed separately through Arduino Library Manager under its upstream license.
