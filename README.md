# GuardianEye – Smart Parental Monitoring System

## Project Overview

GuardianEye is a parental monitoring and control system designed to help parents supervise and manage their children’s computer usage in a safe and efficient way.

The system consists of:

* A Windows desktop application installed on the child’s computer.
* A web dashboard or secondary client used by the parent.
* A backend server responsible for communication and data synchronization.

The application monitors user activity such as running applications, gameplay duration, and screen activity. Parents can remotely manage restrictions, monitor usage statistics, and view live screen streaming when needed.

---

# Main Features

## 1. Process Monitoring

The system continuously monitors running processes on the child’s computer and tracks application usage duration.

Parents can:

* Select monitored applications or games.
* Set daily usage limits.
* Receive usage reports and history.

---

## 2. Playtime Limitation System

Parents can configure maximum allowed playtime for selected games.

Before the allowed time expires:

* The child receives a warning notification 5 minutes before termination.

After the limit is reached:

* The monitored game is automatically closed.
* Reopening the game is blocked until:

  * The next day begins, or
  * The parent manually removes the restriction.

---

## 3. Live Screen Monitoring

The system supports real-time screen streaming using:

* Desktop Duplication API
* H264 encoding via FFmpeg 6.1
* WebSocket communication

Streaming is only activated when requested by the parent in order to:

* Reduce bandwidth usage
* Improve privacy
* Lower hardware resource consumption

Parents can also adjust streaming FPS to optimize network usage.

---

## 4. Remote Management

The parent can remotely:

* Monitor active applications
* Close selected processes
* Lock the device if necessary
* Modify restrictions and limits
* Access activity history

---

## 5. Auto Updater

The client application periodically checks for updates from the server.

When an update is available:

1. The client downloads a temporary updater executable.
2. The updater closes the main application.
3. New files are installed.
4. The application restarts automatically.
5. The updater removes itself after completion.

---

## 6. Background Protection

The application is designed to run in the background and start automatically with Windows.

Additional protection mechanisms are planned to prevent unauthorized shutdown or removal by the child user.

---

# Technologies Used

## Desktop Client

* C++
* DirectX 11
* Dear ImGui
* FFmpeg 6.1
* siocpp

## Backend

* Node.js
* Express.js
* Socket.IO
* FFmpeg

## Database

* MongoDB or SQL-based database

---

# Current Progress

## Completed

* Desktop duplication and frame capture
* H264 encoding implementation
* ImGui rendering window
* Process reading and monitoring
* Process termination by name
* Basic UI implementation
* Backend real-time connection (Socket.IO)
* Live streaming pipeline (Client → Server → FFmpeg → Frontend)

## In Progress

* Authentication system
* Server communication
* Remote synchronization

## Planned

* Full parent dashboard
* Advanced protection system
* Device locking
* Usage analytics
* Website monitoring
* Input activity monitoring
* Anti crack system

---

# Target Platform

* Windows 10 and above
* Compatible with older NVIDIA GPUs such as GTX 750

---

# Future Improvements

* Mobile application support
* AI-based suspicious activity detection
* Website filtering
* Keyboard and mouse activity tracking
* Screenshot history system
*
