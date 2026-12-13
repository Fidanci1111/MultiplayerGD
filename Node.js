const express = require('express');
const app = express();
app.use(express.json());

let rooms = []; // Active rooms in memory

// 1. Get all active rooms (auto-removes rooms inactive for > 60 seconds)
app.get('/rooms', (req, res) => {
    const now = Date.now();
    rooms = rooms.filter(r => now - r.lastPing < 60000);
    res.json(rooms);
});

// 2. Create or heartbeat a room
app.post('/create', (req, res) => {
    const { id, playerName, levelName, cubeID, color1, color2 } = req.body;
    const existing = rooms.find(r => r.id === id);
    if (existing) {
        existing.lastPing = Date.now();
        existing.levelName = levelName;
    } else {
        rooms.push({
            id,
            playerName: playerName || "Player's room",
            levelName: levelName || "Stereo Madness",
            cubeID: cubeID || 1,
            color1: color1 ?? 12,
            color2: color2 ?? 3,
            lastPing: Date.now()
        });
    }
    res.json({ ok: true });
});

app.listen(process.env.PORT || 3000, () => console.log('MultiplayerGD server running'));
