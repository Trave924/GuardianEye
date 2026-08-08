import __dirname from "../util.js";
import path from "path";

export const DownloadCoreFile = (req, res) => {
    res.sendFile(path.join(__dirname, "/public", "Core.exe"));
};

export const DownloadUiFile = (req, res) => {
    res.sendFile(path.join(__dirname, "/public", "UI.exe"));
};

export const DownloadServiceFile = (req, res) => {
    res.sendFile(path.join(__dirname, "/public", "ServiceWatchdog.exe"));
};