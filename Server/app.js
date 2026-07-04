import { Server } from "socket.io";
import express from "express";
import dotenv from "dotenv";

import fs from "fs";
import { exec } from "child_process";

dotenv.config();

const app = express();

app.use("/", express.static("./public"));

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

    socket.on("ListedApps", (data) => {
        console.log(data);
    });

    socket.on("FoundApps", (data) => {
        console.log(data);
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
                            url: "/output.mp4"
                        });

                    }
                );

            });

            writeStream = null;

        }, 3000);

    });

});