# Put it online

The `dist` folder is the whole site: static files, no server. Any static host works if it sends `.wasm` files with the type `application/wasm`. Most hosts do.

## AWS Amplify

```sh
cd cpp/dist && zip -r ../site.zip . && cd ..
aws amplify create-app --name my-site
aws amplify create-branch --app-id APP_ID --branch-name main
aws amplify create-deployment --app-id APP_ID --branch-name main      # gives a jobId and a zipUploadUrl
curl -T site.zip "ZIP_UPLOAD_URL"
aws amplify start-deployment --app-id APP_ID --branch-name main --job-id JOB_ID
```

The files must be at the top of the zip, not inside a `dist` folder. AMPLIFY_TESTED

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
