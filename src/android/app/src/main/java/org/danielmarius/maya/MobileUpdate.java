package org.danielmarius.maya;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.os.Build;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Locale;
import java.util.UUID;

// Only official release assets, checked against the installed application's signer.
final class MobileUpdate {
    private static final String RELEASES = "https://api.github.com/repos/DanielMarius/MayaWinManager/releases?per_page=30";
    private final Context context;
    MobileUpdate(Context context) { this.context = context.getApplicationContext(); }
    private static boolean allowed(URL url) {
        String h = url.getHost().toLowerCase(Locale.US);
        return "https".equals(url.getProtocol()) && (h.equals("api.github.com") || h.equals("github.com") ||
            h.equals("release-assets.githubusercontent.com") || h.equals("objects.githubusercontent.com") ||
            h.equals("github-releases.githubusercontent.com"));
    }
    private static HttpURLConnection open(String address) throws Exception {
        URL url = new URL(address);
        for (int i = 0; i < 6; i++) {
            if (!allowed(url)) throw new Exception("Untrusted update address.");
            HttpURLConnection c = (HttpURLConnection)url.openConnection();
            c.setInstanceFollowRedirects(false); c.setConnectTimeout(12000); c.setReadTimeout(60000);
            c.setRequestProperty("User-Agent", "Maya-Mobile-Updater");
            c.setRequestProperty("Accept", "application/vnd.github+json");
            int status = c.getResponseCode();
            if (status >= 300 && status < 400) {
                String location = c.getHeaderField("Location"); c.disconnect();
                if (location == null) throw new Exception("Invalid update redirect.");
                url = new URL(url, location); continue;
            }
            if (status != 200) { c.disconnect(); throw new Exception("GitHub returned HTTP " + status + "."); }
            return c;
        }
        throw new Exception("Too many update redirects.");
    }
    private static String readText(String url, int limit) throws Exception {
        HttpURLConnection c = open(url);
        try (InputStream in = c.getInputStream(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buf = new byte[8192]; int n;
            while ((n = in.read(buf)) != -1) {
                if (out.size() + n > limit) throw new Exception("Update metadata is too large.");
                out.write(buf, 0, n);
            }
            return new String(out.toByteArray(), StandardCharsets.UTF_8);
        } finally { c.disconnect(); }
    }
    private static String hex(byte[] bytes) {
        StringBuilder s = new StringBuilder();
        for (byte b : bytes) s.append(String.format(Locale.US, "%02x", b & 255));
        return s.toString();
    }
    static String version(String manager, String revision) {
        if (manager == null || !manager.matches("[0-9]+\\.[0-9]+\\.[0-9]+")) return "";
        String rev = revision == null ? "" : revision.replaceFirst("^Rev ", "").trim();
        if (!rev.matches("[0-9]+")) rev = "0";
        return manager + "-rev" + rev;
    }
    static boolean newer(String candidate, String installed) {
        try {
            String[] a = candidate.replace("-rev", ".").split("\\.");
            String[] b = installed.replace("-rev", ".").split("\\.");
            if (a.length != 4 || b.length != 4) return false;
            for (int i = 0; i < 4; i++) {
                long x = Long.parseLong(a[i]), y = Long.parseLong(b[i]);
                if (x != y) return x > y;
            }
        } catch (RuntimeException ignored) { }
        return false;
    }
    JSONObject find(String version) throws Exception {
        if (!version.matches("[0-9]+\\.[0-9]+\\.[0-9]+-rev[0-9]+")) throw new Exception("Pair with a Manager to check its matching version.");
        String name = "MayaMobile-" + version + ".apk";
        JSONArray releases = new JSONArray(readText(RELEASES, 4 * 1024 * 1024));
        for (int i = 0; i < releases.length(); i++) {
            JSONObject release = releases.getJSONObject(i);
            if (release.optBoolean("draft")) continue;
            JSONArray assets = release.optJSONArray("assets"); if (assets == null) continue;
            for (int j = 0; j < assets.length(); j++) {
                JSONObject asset = assets.getJSONObject(j);
                if (!name.equals(asset.optString("name"))) continue;
                String digest = asset.optString("digest");
                if (!digest.matches("sha256:[0-9a-fA-F]{64}")) {
                    for (int k = 0; k < assets.length(); k++) {
                        JSONObject side = assets.getJSONObject(k);
                        if ((name + ".sha256").equals(side.optString("name"))) {
                            String hash = readText(side.getString("browser_download_url"), 1024).trim().split("\\s+")[0];
                            if (hash.matches("[0-9a-fA-F]{64}")) digest = "sha256:" + hash;
                        }
                    }
                }
                if (!digest.matches("sha256:[0-9a-fA-F]{64}")) throw new Exception("Release has no SHA-256 checksum.");
                return new JSONObject().put("url", asset.getString("browser_download_url")).put("sha256", digest.substring(7))
                    .put("version", version);
            }
        }
        return null;
    }
    private Signature[] signatures(PackageInfo p) {
        if (Build.VERSION.SDK_INT >= 28) return p.signingInfo == null ? null : p.signingInfo.getApkContentsSigners();
        return p.signatures;
    }
    private int flags() { return Build.VERSION.SDK_INT >= 28 ? PackageManager.GET_SIGNING_CERTIFICATES : PackageManager.GET_SIGNATURES; }
    File download(JSONObject asset) throws Exception {
        File dir = new File(context.getCacheDir(), "updates");
        if (!dir.isDirectory() && !dir.mkdirs()) throw new Exception("Cannot create update directory.");
        File file = new File(dir, UUID.randomUUID().toString() + ".apk");
        if (!file.createNewFile()) throw new Exception("Cannot create update file.");
        MessageDigest sha = MessageDigest.getInstance("SHA-256");
        HttpURLConnection c = open(asset.getString("url"));
        try (InputStream in = c.getInputStream(); FileOutputStream out = new FileOutputStream(file)) {
            byte[] buf = new byte[32768]; int n; long total = 0;
            while ((n = in.read(buf)) != -1) {
                total += n; if (total > 200L * 1024 * 1024) throw new Exception("APK exceeds the size limit.");
                sha.update(buf, 0, n); out.write(buf, 0, n);
            }
            out.getFD().sync();
        } finally { c.disconnect(); }
        if (!hex(sha.digest()).equalsIgnoreCase(asset.getString("sha256"))) throw new Exception("APK checksum does not match.");
        PackageManager pm = context.getPackageManager();
        PackageInfo installed = pm.getPackageInfo(context.getPackageName(), flags());
        PackageInfo candidate = pm.getPackageArchiveInfo(file.getAbsolutePath(), flags());
        if (candidate == null || !context.getPackageName().equals(candidate.packageName) ||
            !asset.getString("version").equals(candidate.versionName) ||
            candidate.versionCode <= installed.versionCode || signatures(installed) == null ||
            !Arrays.equals(signatures(installed), signatures(candidate)))
            throw new Exception("APK identity, version or signer does not match this installation.");
        return file;
    }
}
