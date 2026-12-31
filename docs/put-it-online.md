# Put it online

The `dist` folder is the whole site: static files, no server. Any static host works if it sends `.wasm` files with the type `application/wasm`. Most hosts do.

## AWS Amplify

Both example sites are there: [C++](https://cpp-website-kit.amplify.app) and [Blood](https://blood-website-kit.amplify.app). We used AWS CLI 2.44.5. Change `my-site` to your own name:

```sh
export CI=true                                   # the command asks no questions
aws amplifygen3 deploy --app my-site --prebuilt cpp/dist -e production
```

The first deploy makes the app. You do not need a config file. "No supported framework detected" is not an error here. If your line is slow, add `--cli-connect-timeout 300 --cli-read-timeout 300`: we used both. Amplify sends `.wasm` files with the correct type.

## Other hosts

| Host | Command | Tested by us |
|---|---|---|
| Vercel | `npx vercel deploy --prod cpp/dist` | No |
| Cloudflare Pages | `npx wrangler pages deploy cpp/dist` | No |
| GitHub Pages | push the content of `dist` to a `gh-pages` branch | No |

## After it is online

Run the check tool on the real address:

```sh
node check/check.mjs https://your-site.example
```
