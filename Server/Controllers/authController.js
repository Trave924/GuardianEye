import bcrypt from "bcryptjs";
import jwt from "jsonwebtoken";

import { Parent } from "../Models/Parent.js";
import { Device } from "../Models/Device.js";

const generateToken = (parentId) => {
    return jwt.sign({ id: parentId }, process.env.JWT_SECRET, {
        expiresIn: process.env.JWT_EXPIRES_IN || "7d",
    });
};

// POST /auth/register
// Body: { name, password, hwid }
// The hwid must belong to a device that already contacted the server
// (via the "DeviceHandshake" socket event) and is not claimed by a parent yet.
// Note: this system is designed for ONE parent account per family/installation.
export const Register = async (req, res) => {
    try {
        const { name, password, hwid } = req.body;

        if (!name || !password || !hwid) {
            return res.status(400).json({ message: "name, password and hwid are required" });
        }

        if (password.length < 6) {
            return res.status(400).json({ message: "password must be at least 6 characters" });
        }

        const existingParentsCount = await Parent.countDocuments();
        if (existingParentsCount > 0) {
            return res.status(403).json({
                message: "A parent account already exists for this system. Please login instead.",
            });
        }

        const device = await Device.findOne({ hwid });
        if (!device) {
            return res.status(404).json({
                message: "This device hasn't contacted the server yet. Please start the child app first.",
            });
        }

        if (device.claimed) {
            return res.status(409).json({ message: "This device is already linked to a parent account" });
        }

        const salt = await bcrypt.genSalt(10);
        const hashedPassword = await bcrypt.hash(password, salt);

        const parent = await Parent.create({
            name,
            hwid,
            password: hashedPassword,
        });

        device.claimed = true;
        device.parent = parent._id;
        await device.save();

        const token = generateToken(parent._id);

        return res.status(201).json({
            token,
            parent: {
                id: parent._id,
                name: parent.name,
                hwid: parent.hwid,
            },
        });
    } catch (err) {
        console.error(err);
        return res.status(500).json({ message: "Server error" });
    }
};

// POST /auth/login
// Body: { password }
// There is only ever one parent account per installation, so the password
// alone is enough to identify it — no need to wait for the device to
// re-broadcast its hwid every time someone wants to log in.
export const Login = async (req, res) => {
    try {
        const { password } = req.body;

        if (!password) {
            return res.status(400).json({ message: "password is required" });
        }

        const parent = await Parent.findOne();
        if (!parent) {
            return res.status(401).json({ message: "Invalid password" });
        }

        const isMatch = await bcrypt.compare(password, parent.password);
        if (!isMatch) {
            return res.status(401).json({ message: "Invalid password" });
        }

        const token = generateToken(parent._id);

        return res.status(200).json({
            token,
            parent: {
                id: parent._id,
                name: parent.name,
                hwid: parent.hwid,
            },
        });
    } catch (err) {
        console.error(err);
        return res.status(500).json({ message: "Server error" });
    }
};

// GET /auth/me  (protected)
export const GetMe = async (req, res) => {
    try {
        const parent = await Parent.findById(req.parentId).select("-password");
        if (!parent) {
            return res.status(404).json({ message: "Parent not found" });
        }
        return res.status(200).json({ parent });
    } catch (err) {
        console.error(err);
        return res.status(500).json({ message: "Server error" });
    }
};
