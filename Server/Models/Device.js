import mongoose from "mongoose";

const deviceSchema = new mongoose.Schema(
    {
        hwid: {
            type: String,
            required: true,
            unique: true,
            trim: true,
        },
        claimed: {
            type: Boolean,
            default: false,
        },
        parent: {
            type: mongoose.Schema.Types.ObjectId,
            ref: "Parent",
            default: null,
        },
        lastSeenAt: {
            type: Date,
            default: Date.now,
        },
    },
    { timestamps: true }
);

export const Device = mongoose.model("Device", deviceSchema);
