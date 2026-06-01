# GuardianEye – Smart Parental Monitoring System

## 📌 Overview

GuardianEye is a parental monitoring and control system designed to help parents supervise and manage their children’s computer usage in a safe and efficient way.

The system consists of:

- Windows background service installed on the child’s computer
- Service Watchdog responsible for auto-registration and launching all components
- Backend server for communication and synchronization
- Web dashboard / parent client for control and monitoring

The system tracks application usage, gameplay time, and screen activity, while allowing parents to remotely manage restrictions and view live screen streams.

---

## 🧠 System Architecture
Backend / Web Server
↓
Service Watchdog
↓
Core Client (Main Client)
↓
UI Client

---

### Internal Communication Flow

- Service Watchdog automatically registers and launches all clients
- All clients are started automatically with one action
- Communication between clients is handled using Named Pipes
- Core Client acts as the main logic hub
- UI Client handles rendering and user interaction
- Texture sharing between Core and UI uses Shared Handles

---

## ⚙️ Main Features

### 1. Process Monitoring

- Tracks running applications in real-time
- Measures usage duration per application

Parents can:
- Select monitored apps/games
- Set daily usage limits
- Receive reports and history

---

### 2. Playtime Limitation System

- Warns user 5 minutes before limit ends
- Automatically closes the game when limit is reached
- Blocks reopening until:
  - Next day resets
  - Or parent removes restriction

---

### 3. Live Screen Monitoring

Uses:
- Desktop Duplication API
- H264 encoding via FFmpeg 6.1
- WebSocket communication

Features:
- Activated only on demand
- Adjustable FPS for bandwidth optimization
- Optimized for privacy and performance

---

### 4. Remote Management

Parents can:
- Monitor active applications
- Close processes remotely
- Lock device
- Modify restrictions
- View activity history

---

### 5. Auto Updater

Flow:
1. Download temporary updater
2. Close main application
3. Install new version
4. Restart application
5. Self-remove updater

---

### 6. Background Protection

- Runs as Windows Service
- Starts automatically with OS
- Ensures continuous execution without user login

---

### 7. Client Internal System

- Watchdog handles startup and orchestration
- Core Client handles logic and system operations
- UI Client handles interface and rendering
- Communication via Named Pipes
- Core ↔ UI texture sharing via Shared Handles

---

## 🧰 Technologies Used

### Desktop Client
- C++
- DirectX 11
- Dear ImGui
- FFmpeg 6.1
- SIOCPP

### Backend
- Node.js
- Express.js
- Socket.IO
- FFmpeg

### Database
- MongoDB / SQL

---

## 📊 Current Progress

### ✅ Completed
- Desktop duplication & frame capture
- H264 encoding pipeline
- ImGui UI system
- Process monitoring & termination
- Backend real-time communication
- Live streaming pipeline
- Service Watchdog system
- Named Pipes communication
- Shared handle texture sharing

### 🚧 In Progress
- Authentication system
- Server synchronization
- Remote coordination improvements
- Internal client orchestration refinement

### 📌 Planned
- Parent dashboard UI
- Device locking system
- Usage analytics
- Website filtering
- Input monitoring
- Anti-tamper / anti-crack system

---

## 🎯 Target Platform

- Windows 10+
- Compatible with older GPUs (e.g. GTX 750)

---

## 🚀 Future Improvements

- Mobile application support
- AI-based behavior detection
- Website filtering system
- Keyboard & mouse tracking
- Screenshot history system