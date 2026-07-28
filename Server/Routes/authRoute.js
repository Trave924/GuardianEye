import express from "express";

import { Register, Login, GetMe } from "../Controllers/authController.js";
import { RequireAuth } from "../Middlewares/authMiddleware.js";

const router = express.Router();

router.post("/register", Register);
router.post("/login", Login);
router.get("/me", RequireAuth, GetMe);

export const AuthRoute = router;
