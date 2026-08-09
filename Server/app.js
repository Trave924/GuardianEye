import { Server } from "socket.io";
import express from "express";
import dotenv from "dotenv";

import fs from "fs";
import path from "path";
import { exec } from "child_process";

import { connectDB } from "./config/db.js";
import { AuthRoute } from "./Routes/authRoute.js";
import { MainPageRoute } from "./Routes/mainPageRoute.js";
import { Device } from "./Models/Device.js";
import { DownloadCoreFile, DownloadServiceFile, DownloadUiFile } from "./Controllers/filesController.js";

dotenv.config();

await connectDB();

const app = express();

const version = "0.9.11"
const coreHash = "5855b4ad79598bd9c105591dfef59b768df3c54442d87b854503d7732b1feaae"
const uiHash = "07fda4bfc32e65ceecc50dae4d8b1d856ab9592e388396d77cea2abe80bae591"
const serviceHash = "891ccb791f781eb67125ec4a0655e6c5662cbd6c704b14e2ef37a4f36b2ad5c8"

app.use(express.json());
app.use("/auth", AuthRoute);
app.use("/", express.static("./public/Main"));
app.use("/", express.static("./public"));
app.use("/login.html", express.static("./public/Login"));

app.get(["/output.mp4", "/output.mp4/"], (req, res) => {
	res.sendFile(path.resolve("public/output.mp4"));
});

app.get("/core", DownloadCoreFile);
app.get("/ui", DownloadUiFile);
app.get("/service", DownloadServiceFile);

app.use(MainPageRoute);

const expressServer = app.listen(process.env.PORT, () => {
	console.log("listening");
});

const io = new Server(expressServer, {
	cors: {
		origin: "*",
	},
});

// Serializes ffmpeg conversions so periodic flushes never race on output.mp4.
let conversionQueue = Promise.resolve();

function enqueueConversion(file, fps, onReady) {
	conversionQueue = conversionQueue.then(
		() =>
			new Promise((resolve) => {
				exec(
					`ffmpeg -y -framerate ${fps} -f h264 -i ${file} -c:v copy -movflags +faststart ./public/output.mp4`,
					(err, stdout, stderr) => {
						fs.unlink(file, () => { });
						if (err) {
							console.log(stderr);
						} else {
							console.log("done");
							onReady("/output.mp4?v=" + Date.now());
						}
						resolve();
					}
				);
			})
	);
}

io.on("connection", (socket) => {
	let writeStream = null;
	let timeout = null;
	let tick = 0;
	let seq = 0;
	let streamStart = 0;
	let currentFile = null;

	const flush = () => {
		if (!writeStream) return;

		clearTimeout(timeout);
		timeout = null;

		const file = currentFile;
		const fps = tick || 1;

		writeStream.end(() => {
			enqueueConversion(file, fps, (url) => {
				io.emit("video-ready", { url });
			});
		});

		writeStream = null;
		currentFile = null;
	};

	socket.on("DeviceHandshake", async (data) => {
		try {
			const hwid = data && data[0];

			if (!hwid) return;

			let device = await Device.findOne({ hwid });

			if (!device) {
				device = await Device.create({ hwid });
			} else {
				device.lastSeenAt = new Date();
				await device.save();
			}

			socket.hwid = hwid;

			if (!device.claimed) {
				io.emit("PendingDevice", { hwid: device.hwid });
			}
		} catch (err) {
			console.error("DeviceHandshake error:", err.message);
		}
	});

	socket.on("ListedApps", (data) => {
		console.log(data);
	});

	socket.on("FoundApps", async (data) => {
		if (data.length > 0) {
			let hwid = data[0];
			const times = [];

			for (let i = 1; i < data.length;) {
				if (data[i] == "") {
					i += 2;
					continue;
				}
				times.push({
					name: data[i++],
					time: Number(data[i++]),
				});
			}

			for (const time of times) {
				const result = await Device.updateOne(
					{
						hwid,
						"times.name": time.name
					},
					{
						$set: {
							"times.$.time": time.time,
						}
					}
				);

				if (result.matchedCount === 0) {
					await Device.updateOne(
						{ hwid },
						{
							$push: {
								times: time
							}
						}
					);
				}
			}

			io.emit("apps-usage", {
				hwid,
				times,
			});
		}
	});

	socket.on("TcpApps", async (data) => {
		if (data.length > 0) {
			let hwid = data[0];
			const sessions = [];

			for (let i = 1; i < data.length;) {
				if (data[i] == "") {
					i += 3;
					continue;
				}
				sessions.push({
					name: data[i++],
					download: Number(data[i++]),
					upload: Number(data[i++])
				});
			}

			for (const s of sessions) {
				const result = await Device.updateOne(
					{
						hwid,
						"session.name": s.name
					},
					{
						$set: {
							"session.$.download": s.download,
							"session.$.upload": s.upload
						}
					}
				);

				if (result.matchedCount === 0) {
					await Device.updateOne(
						{ hwid },
						{
							$push: {
								session: s
							}
						}
					);
				}
			}

			io.emit("tcp-usage", {
				hwid,
				sessions,
			});
		}
	});

	socket.on("VersionCheck", (data) => {
		switch (data[0]) {
			case 0:
				socket.emit("GetVersion", [0, version]);
				break;
			case 1:
				socket.emit("GetVersion", [1, coreHash]);
				break;
			case 2:
				socket.emit("GetVersion", [2, uiHash]);
				break;
			case 3:
				socket.emit("GetVersion", [3, serviceHash]);
				break;

			default:
				break;
		}
	});

	// Sent by the parent dashboard on load to fetch the latest stored
	// usage data for the linked device. data = hwid string
	socket.on("get-device-data", async (data) => {
		try {
			const hwid = typeof data === "string"
				? data
				: data && (data.hwid || data[0]);

			if (!hwid) return;

			const device = await Device.findOne({ hwid });
			if (!device) return;

			socket.emit("device-data", {
				hwid: device.hwid,
				times: device.times,
				session: device.session,
				full: device.full,
			});
		} catch (err) {
			console.error("get-device-data error:", err.message);
		}
	});

	socket.on("disconnect", async (reason) => {
		flush();

		let hwid = socket.hwid;
		const device = await Device.findOne({ hwid });
		if (!device) {
			console.log("failed to add session data usage");
			return;
		}

		for (const s of device.session) {
			const result = await Device.updateOne(
				{
					hwid,
					"full.name": s.name
				},
				{
					$inc: {
						"full.$.download": s.download,
						"full.$.upload": s.upload
					}
				}
			);

			if (result.matchedCount === 0) {
				await Device.updateOne(
					{ hwid },
					{
						$push: {
							full: s
						}
					}
				);
			}
		}

		await Device.updateOne(
			{ hwid },
			{
				$set: {
					session: []
				}
			}
		);

	});

	socket.on("SettingTerminateButton", (data) => {
		console.log(data);
	});

	socket.on("frame", (data) => {
		if (!data || !data[0]) return;

		if (!writeStream) {
			currentFile = `stream_${seq++}.h264`;
			writeStream = fs.createWriteStream(currentFile);
			streamStart = Date.now();
			console.log("starting stream", currentFile);
		}

		writeStream.write(data[0]);
		tick = data[1];

		clearTimeout(timeout);
		timeout = setTimeout(flush, 3000);

		// Force a segment periodically so the parent gets fresh video
		// even while the child keeps streaming continuously.
		if (Date.now() - streamStart >= 5000) {
			flush();
		}
	});
});
