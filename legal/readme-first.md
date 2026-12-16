# Lumen: Read Me First

Thank you for choosing Lumen. Version 1.x. (This guide is the same for the full version and the free trial. The trial files are called **Lumen Trial**.)

## 1. Install

### Windows (10 or 11, 64-bit)
1. Copy the whole **Lumen.vst3** folder into `C:\Program Files\Common Files\VST3\`. Windows may ask for administrator permission.
2. In FL Studio, go to **Options > Manage plugins > Find installed plugins**. In Ableton Live, go to **Preferences > Plug-ins** and click **Rescan**.
3. Add Lumen to a channel or track.

### Mac (Apple Silicon or Intel)
1. Unzip the download.
2. In Finder, press **Shift + Command + G**, paste `~/Library/Audio/Plug-Ins/VST3` and press Enter. Drag **Lumen.vst3** into that folder (FL Studio, Ableton Live and most DAWs use this one).
3. For Logic Pro, do the same with `~/Library/Audio/Plug-Ins/Components` and **Lumen.component**. To run Lumen without a DAW, drag **Lumen.app** into your Applications folder.
4. **Unblock Lumen.** macOS only lets you open apps from the App Store and identified developers. Lumen isn't on that list yet, so macOS blocks it, or your DAW doesn't show it. The next three steps take 30 seconds. First open Terminal: press **Command + Space**, type **Terminal** and press Enter.
5. Copy this whole line, paste it into Terminal and press Enter: `find ~/Library/Audio/Plug-Ins /Applications -maxdepth 2 -iname "Lumen*" -exec xattr -dr com.apple.quarantine {} \;`
6. Nothing is printed when it works. That is normal. The line only removes the "downloaded from the internet" mark from Lumen's files. It doesn't change any of your Mac's security settings.
7. Restart your DAW and rescan plugins. FL Studio: **Options > Manage plugins > Find installed plugins**. Ableton Live: **Preferences > Plug-ins**, then **Rescan**. Logic Pro: **Logic Pro > Settings > Plug-in Manager**, select Lumen, click **Reset & Rescan Selection**.

Still blocked? Two more things to try:
- Open **System Settings > Privacy & Security**, scroll down to the Security section, find the message about Lumen and click **Open Anyway**. Then try again.
- If macOS says Lumen is "damaged", run this line in Terminal, then try again: `find ~/Library/Audio/Plug-Ins /Applications -maxdepth 2 -iname "Lumen*" -exec codesign --force --deep --sign - {} \;`

The same steps, with a button that copies the line: https://lumenaudiovst.com/mac-help.html

You can also run **Lumen.exe** (Windows) or **Lumen.app** (Mac) without a DAW.

## 2. Activate (only if your version of Lumen asks for a key)

If you see an **Activate Lumen** window or a **License** button, you need your licence key. If not, skip to the next section.

1. Open Lumen. Click **License**.
2. Paste the licence key from your purchase email or the page you saw after paying, and click **Activate**.
3. Your key works on up to 2 computers. To move it to another computer, click **License > Deactivate this computer** on the old one.

If you try to use the key on a third computer, Lumen offers you a way to buy another licence.

## 3. Included in this folder

- **LICENSE-AND-TERMS.txt**: what you can and can't do with Lumen.
- **PRIVACY-AND-DATA.txt**: what data we collect, who we share it with, and where it is stored.
- **REFUND-POLICY.txt**: you can ask for a refund within 4 days of buying.
- **INTERNATIONAL-USE.txt**: availability, tax, currency and your rights abroad.

The most recent versions are always on https://lumenaudiovst.com.

## 4. Help

Email support@lumenaudiovst.com. Please include your operating system, DAW and Lumen version.
