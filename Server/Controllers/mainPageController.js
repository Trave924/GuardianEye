import __dirname from "../util.js";
import path from "path";

export const GetMainPage = (req, res) => {
    res.sendFile(path.join(__dirname, "/public"));
};