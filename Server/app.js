import { Server } from "socket.io";
import express from "express";
import dotenv from "dotenv";

import fs from "fs";
import { exec } from "child_process";

import { connectDB } from "./config/db.js";
import { AuthRoute } from "./Routes/authRoute.js";
import { MainPageRoute } from "./Routes/mainPageRoute.js";
import { Device } from "./Models/Device.js";

dotenv.config();

await connectDB();

const app = express();

app.use(express.json());
app.use("/auth", AuthRoute);
app.use("/", express.static("./public/Main"));
app.use("/login.html", express.static("./public/Login"));
app.use(MainPageRoute);

const expressServer = app.listen(process.env.PORT, () => {
	console.log("listening");
});

const io = new Server(expressServer, {
	cors: {
		origin: "*",
	},
});

io.on("connection", (socket) => {
	let writeStream = null;
	let timeout = null;
	let tick = 0;

	// Sent automatically by the child device app on startup.
	// data = { hwid: string }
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

		}
	});

	socket.on("disconnect", async (reason) => {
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
		if (!writeStream) {
			console.log("starting stream");

			writeStream = fs.createWriteStream("stream.h264");
		}

		writeStream.write(data[0]);
		tick = data[1];

		clearTimeout(timeout);

		timeout = setTimeout(() => {
			console.log("stream ended");

			writeStream.end(() => {
				exec(
					`ffmpeg -y -framerate ${tick} -f h264 -i stream.h264 -c:v copy ./public/output.mp4`,
					(err, stdout, stderr) => {
						if (err) {
							console.log(stderr);
							return;
						}

						console.log("done");

						socket.emit("video-ready", {
							url: "/output.mp4",
						});
					},
				);
			});

			writeStream = null;
		}, 3000);
	});
});
