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
        times: [{
            name: {
                type: String,
                default: "",
            },
            time: {
                type: Number,
                default: 0,
            }
        }],
        session: [{
            name: {
                type: String,
                default: "",
            },
            download: {
                type: Number,
                default: 0,
            },
            upload: {
                type: Number,
                default: 0,
            }
        }],
        full: [{
            name: {
                type: String,
                default: 0,
            },
            download: {
                type: Number,
                default: 0,
            },
            upload: {
                type: Number,
                default: 0,
            }
        }],
        events: [{
            name: {
                type: String,
                default: "",
            },
            hours: {
                type: Number,
                default: 0,
            },
            mins: {
                type: Number,
                default: 0,
            }
        }],

    },
    { timestamps: true }
);

export const Device = mongoose.model("Device", deviceSchema);
