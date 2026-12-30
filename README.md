# Dimonix Games

Independent voxel sandbox game prototypes by Dimonix. The repository also hosts the Dimonix Store demo site and activation API.

## Projects
- **Minecraft Bedrock by Dimonix** — original C++ voxel sandbox project.
- **Minecraft Java by Dimonix** — separate Java desktop project: https://github.com/Dimonix-Developer/Minecraft-Java-by-Dimonix-

These are independent projects, not affiliated with Mojang or Microsoft. They do not provide official Minecraft files or licenses.

## Dimonix Store
GitHub Pages site: `docs/index.html`

The site includes:
- Chatly ID sign-in using the existing `chatly-19613` Firebase Authentication project.
- Demo store checkout (no real payment and no card collection).
- One-time numeric activation codes (15 or 25 digits).
- User-bound activation and license records.
- "My purchases" recovery page for previously issued codes.
- Optional email confirmation via Resend. The email clearly says it is a demo order, not a real payment receipt.

## Backend
- `server/index.js` — Node.js/Express API.
- `package.json` — server dependencies.
- `firestore.rules` — deny-all client rules; all writes happen through Firebase Admin SDK.
- Firebase project `chatly-19613` is used only to verify Chatly ID accounts.
- Firebase project `dimonix-server-minecraft` stores activation codes, orders, and licenses.

### Required protected environment variables
Set these in the Render service dashboard; never commit them to GitHub and never paste private keys into public issues or source files.

- `CHATLY_SERVICE_ACCOUNT_JSON`: service-account JSON from Firebase project `chatly-19613` (server-side token verification).
- `MINECRAFT_SERVICE_ACCOUNT_JSON`: service-account JSON from Firebase project `dimonix-server-minecraft` (Firestore Admin access).
- `CODE_ENCRYPTION_KEY`: a randomly generated secret of at least 32 characters. The server derives its 32-byte AES-256 key from this value using SHA-256. Keep it unchanged and backed up; changing it prevents recovery of existing order codes.
- `RESEND_API_KEY`: optional Resend API key for email.
- `MAIL_FROM`: optional verified sender address, e.g. `Dimonix Store <orders@your-verified-domain.example>`.
- `PORT`: supplied by Render.

### Firebase setup
1. Open Firebase Console and select `dimonix-server-minecraft`.
2. Create the Firestore database.
3. Publish `firestore.rules` to that project's Firestore rules.
4. Create a service account for this project and keep its JSON private.
5. In `chatly-19613`, create a separate service account for server-side verification of Chatly ID tokens.
6. Add both JSON documents as protected environment variables in Render.

Do not put service-account JSON or email API keys in the website JavaScript. Firestore rules deny all direct browser access by design; the trusted server uses Firebase Admin SDK.

### Deploy backend on Render
Create a Web Service from this GitHub repository:
- Runtime: Node
- Branch: `main`
- Build command: `npm install`
- Start command: `npm start`
- Health check: `/api/health`
- Free plan can sleep when idle; first request may take time to wake it.

The frontend currently expects `https://dimonix-server-minecraft.onrender.com`. If Render gives a different hostname, update `API_BASE` in `docs/index.html`.

### Chatly ID redirect
The Chatly ID site now allows the exact return path `/Minecraft-Bedrock-by-Dimonix/`. The store and Chatly ID pages share the GitHub Pages origin and Firebase Auth project.

### API
- `GET /api/health`
- `GET /api/me` (Chatly ID Firebase ID token required)
- `POST /api/purchase` with `{"game":"java"}` or `{"game":"bedrock"}`
- `POST /api/activate` with `{"game":"java","code":"15-or-25-digits"}`

The backend generates codes with Node's cryptographic random generator (not an AI guess), stores SHA-256 hashes for redemption, and stores an encrypted recovery copy in private order records. Redemption is a Firestore transaction and cannot be reused. Purchase-created codes are bound to the Chatly UID that placed the order.

## Demo-only notice
The "Buy" button does not charge money. No card details are requested. The generated email is a demo order confirmation, not a fiscal receipt and not proof of payment.


## Separate Windows launcher and splash
The Windows build now produces three separate files:
- `DimonixBedrockLauncher.exe` — start this file first.
- `DimonixBedrockSplash.exe` — separate branded splash window, launched by the launcher.
- `MinecraftBedrockByDimonix.exe` — the current game prototype.

Keep all three files together in the same folder and run `DimonixBedrockLauncher.exe`. The launcher waits for the splash to close, then starts the game. The splash is a separate executable, not compiled into the game EXE.

The current game remains an early Windows UI prototype with account/license flow; it is not yet a complete 3D Minecraft-compatible game.
