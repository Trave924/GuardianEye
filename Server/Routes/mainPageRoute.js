import express from "express";

import { GetMainPage } from "../Controllers/mainPageController.js"

const router = express.Router();

router.route("/")
    .get(GetMainPage);

export const MainPageRoute = router;