# Prompts: let Claude into the car

## Put the relay online
```
Read relay/README.md. Run the relay test on my computer first and tell me the result. Then help me put it on my own Cloudflare account, one step at a time. I've never used Cloudflare. Don't print my keys in this chat: tell me which file to open and what to paste where.
```

## Write the car program
```
Read "What the car program must do" in relay/README.md, relay/src/crypt.js and relay/test/fake-car.mjs. Write that program in C for my Windows CE [version] unit, built with tools/mkpe.py. Read the car key from a file, never put it in the code. Allow writing only in [folders], never in the start-up folder. First compile the encryption for my computer and check it against crypt.js. Then test the whole thing against the relay on my computer before anything goes to the car.
```

## First try from your phone
```
Is my car online? Show me the screen, then list the files in [persistent folder]. Don't change anything yet.
```
