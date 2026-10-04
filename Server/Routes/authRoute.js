import express from "express";

import { Register, Login, GetMe, RegisterClient, SendData } from "../Controllers/authController.js";
import { RequireAuth } from "../Middlewares/authMiddleware.js";

const router = express.Router();

router.post("/register", Register);
router.post("/login", Login);
router.get("/me", RequireAuth, GetMe);

router.post("/api/device/handshake", RegisterClient);
router.post("/api/device/sendData", SendData);
export const AuthRoute = router;
