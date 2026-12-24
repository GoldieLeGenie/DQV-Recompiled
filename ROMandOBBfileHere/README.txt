Put your own copies of the game here before running build.bat (or build.ps1):

- Your European Dragon Quest V ROM for Nintendo DS (game code YV5P):
  the .nds file, or a .zip that contains it. Required.
- The data file of the Android version of Dragon Quest V
  (main.xxxxx.com.square_enix.android_googleplay.dq5.obb, and its patch.xxxxx
  file if you have one). Optional: it gives the game the HD music and sound
  effects of the mobile version, and the setting "Sound: DS / HD". Without it,
  or if it holds no sounds, the game uses the DS sound.

build.ps1 extracts them into the assets folder (only when assets is missing
something) and packs everything into dist\DragonQuestV.exe.
To extract the HD sound again (another .obb), delete assets\data\SOUND\MOBILE.
These files are never added to git.
