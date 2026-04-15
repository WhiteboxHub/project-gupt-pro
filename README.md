# 💠 Gupt Pro

**Gupt Pro** is a high-fidelity, high-speed, and truly standalone remote desktop application. Built with **Tauri v2** and a custom **Native Rust Engine**, it delivers a premium, zero-dependency experience across Windows, macOS, and Linux.

![Gupt Pro Aesthetic](https://raw.githubusercontent.com/WhiteboxHub/project-gupt-pro/master/app-preview.png)

## 🚀 Key Features

*   **Standalone Architecture**: No external binaries or sidecars required. Everything is bundled into a single, tiny executable.
*   **Native Rust Engine**: High-performance screen capture and input injection powered by native OS APIs.
*   **Midnight Command UI**: A premium, "Glassmorphism" interface designed for focus and speed.
*   **Zero-Lag Streaming**: Uses optimized JPEG encoding over a raw TCP stream for transparent, real-time control.
*   **Cross-Platform**: Unified codebase that compiles natively for Windows (x64), Mac (Apple Silicon/Intel), and Linux.

## 🛠️ Technology Stack

- **Frontend**: HTML5, Vanilla CSS (Custom Design System), Javascript.
- **Backend**: Rust (Tauri v2).
- **Core Engine**:
    - `scrap`: Native OS Screen Capture.
    - `enigo`: Native Input Injection (Mouse/Keyboard).
    - `image`: Turbo-JPEG standard encoding.
    - `tokio`: Async networking for ultra-low latency.

## 📦 Building from Source

### Prerequisites
- [Rust](https://rustup.rs/) (Stable)
- [Node.js](https://nodejs.org/) (v18+)
- [Tauri CLI](https://tauri.app/v1/guides/getting-started/prerequisites)

### Steps
1.  **Clone the Repository**
    ```bash
    git clone https://github.com/WhiteboxHub/project-gupt-pro.git
    cd project-gupt-pro
    ```

2.  **Install Frontend Dependencies**
    ```bash
    npm install
    ```

3.  **Run in Debug Mode**
    ```bash
    npm run tauri dev
    ```

4.  **Build Final Executable**
    ```bash
    npm run tauri build
    ```

## 🛡️ Security
Gupt Pro follows a **Zero-Trust** model. All connections are direct IP-to-IP by default, ensuring your data never touches a third-party server.

---

Built with ❤️ by **WhiteboxHub**
