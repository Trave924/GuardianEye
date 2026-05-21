const video = document.querySelector("video");

const socket = io();

socket.on("video-ready", (data) => {
    video.src = data.url;

});

video.src = "/output.mp4"