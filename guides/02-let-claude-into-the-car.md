# 02. Let Claude into the car

> **In plain words:** a small program in the car keeps asking a small program in the cloud "anything for me?". Claude puts jobs there. After this you can sit in the car, talk to Claude on your phone, and it takes screenshots, taps the screen, reads and writes files, and starts or stops programs. No laptop.
>
> **You do:** make a free Cloudflare account, paste one link into Claude. **Your AI does:** the rest.
> **Prompts for this guide:** [prompts/02-let-claude-into-the-car.md](../prompts/02-let-claude-into-the-car.md)

You can skip this one and work from a laptop on the car's Wi-Fi. But it saves the most walking.

## How it fits together

```mermaid
sequenceDiagram
  participant C as Claude
  participant R as Relay (Cloudflare)
  participant A as Car program
  C->>R: "take a screenshot"
  A->>R: anything for me?
  R->>A: the job
  A->>R: the picture
  R->>C: the picture
```

The car always calls out, so nothing on the internet can connect to the car directly. Windows CE is too old for modern secure connections (HTTPS), so every message is encrypted and signed by our own code with a key only the two ends know.

## Step 1. Test it with no car
Your AI runs `node test/relay.test.mjs` in [`relay/`](../relay). It starts a pretend car and checks every tool.

## Step 2. Make your keys
`node make-keys.mjs` writes `car-keys.txt`. Keep that file private.

## Step 3. Put the relay online
Follow [relay/README.md](../relay/README.md). It runs on Cloudflare's free plan.

## Step 4. The car program
Ours is called **CarLink**. Its source isn't in the repo yet, so your AI writes one from [the message format](../relay/README.md#what-the-car-program-must-do). The pretend car in [`relay/test/fake-car.mjs`](../relay/test/fake-car.mjs) does the same job in about 50 lines.

Limits worth keeping:
- Writing is allowed only in a few folders, **never in the start-up folder**
- The old version of every file is kept as `.bak`
- Each job runs once, even if it arrives twice
- A file replaces the old one only after its checksum matches

Start it by hand first. Add it to the start-up folder when it has survived a few days.

## Step 5. Connect Claude
On claude.ai, go to [Connectors](https://claude.ai/customize/connectors), choose **Add**, then **Add custom connector**, and paste your private link:

```
https://<your relay address>/mcp/<your MCP_TOKEN>
```

Choose **No sign-in** if it asks. The secret is in the link, so treat the link like a password. The connector then works in Claude on your phone too.

Say: *"Is my car online? Show me the screen."*

## What we measured
- The car is online about 33 seconds after it starts
- A screenshot takes about 7 seconds
- Video, including fast CarPlay, does not show up in screenshots. The video layer is separate

## Done when
- [ ] Claude on your phone shows you a picture of your car's screen
- [ ] Claude can write a small text file to the car and read it back
- [ ] It still works after a car restart

Next: [03. CarPlay on the old phone](03-carplay-on-the-old-phone.md)
