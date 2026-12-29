# Makes NineMensMorris-windows.zip, ready to download and play.
# Run it with: mingw32-make release
$ErrorActionPreference = 'Stop'

$folder = 'release\NineMensMorris'
$zip = 'release\NineMensMorris-windows.zip'

if (Test-Path release) { Remove-Item release -Recurse -Force }
New-Item -ItemType Directory $folder | Out-Null

Copy-Item NineMensMorris.exe, SDL2.dll $folder
Copy-Item assets $folder -Recurse

@'
NINE MEN'S MORRIS

To play
  1. Unzip the whole folder. Do not start the game from inside the zip.
  2. Open NineMensMorris.exe.

Windows may say "Windows protected your PC", because the game is not signed.
Click "More info", then "Run anyway".

Keep SDL2.dll and the assets folder next to NineMensMorris.exe.
The rules are in the game, on the menu.

Made with SDL2 (www.libsdl.org, zlib license), stb_image (public domain) and
the Almendra font.
'@ | Set-Content "$folder\Read me.txt" -Encoding utf8

Compress-Archive $folder $zip
'{0}: {1:N1} MB' -f $zip, ((Get-Item $zip).Length / 1MB)
