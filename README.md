# 🟩 PixelCube 3DS

🎮 **Platform:** Nintendo 3DS / 2DS | 💻 **Language:** C / citro2d | 📦 **Format:** `.cia`

**PixelCube 3DS** is a retro 2D cube platformer homebrew game for the Nintendo 3DS. Jump across 5 levels, stomp patrolling enemies, customize your cube's skin on the touch screen, and defeat the Final Boss!

---

## ✨ Features

* **5 Handcrafted Levels** ending with an epic **Final Boss** battle.
* **Touch Screen Menu** with a live **Change Icon / Skin** selector (4 colors).
* **Custom HOME Menu Icon, Banner & Chiptune Jingle**.
* Runs at a smooth **60 FPS** on both Old 3DS/2DS and New 3DS/2DS.

---

## 🎮 Controls

| Input | Action |
| :--- | :--- |
| **D-Pad (⬅️ / ➡️)** | Move left / right |
| **A** or **B** | Jump (land on enemies' heads to defeat them!) |
| **Touch Screen** | Navigate title menu, switch cube skins, or return to menu |
| **Start** | Exit to HOME Menu |

---

## 📥 Installation (Nintendo 3DS with Luma3DS)

### Option A: Wireless Install via QR Code (FBI)
1. Ensure your 3DS is connected to Wi-Fi and open **FBI**.
2. Go to **Remote Install** > **Scan QR Code**.
3. Scan the QR code below (or from the **[Releases](../../releases/latest)** page) and confirm installation:

![FBI QR Code](../../releases/download/latest/qr.png)

### Option B: Manual Install via SD Card
1. Go to the **[Releases](../../releases/latest)** page and download **`PixelCube3DS.cia`**.
2. Copy **`PixelCube3DS.cia`** to your 3DS SD card (e.g. inside the `cias/` folder).
3. Open **FBI** on your 3DS, navigate to `SD` > `cias/`, select **`PixelCube3DS.cia`**, and choose **Install and delete CIA**.

---

## 🛠️ Automated Cloud Build
Every commit automatically builds the `.cia` file and QR code using **GitHub Actions**, **devkitARM**, **citro2d**, **bannertool**, and **makerom**.
