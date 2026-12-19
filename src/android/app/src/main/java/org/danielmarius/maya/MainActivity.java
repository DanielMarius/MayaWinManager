package org.danielmarius.maya;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.pm.PackageManager;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.AudioFormat;
import android.media.AudioRecord;
import android.media.MediaRecorder;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.content.Intent;
import android.net.Uri;
import android.text.InputType;
import android.util.Base64;
import android.view.Gravity;
import android.view.View;
import android.widget.*;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

public final class MainActivity extends Activity {
    private static final int BG = 0xff101320, CARD = 0xff1a2037, BLUE = 0xff72baff, TEXT = 0xffe6edff, MUTED = 0xffa1abc9;
    private final ExecutorService network = Executors.newFixedThreadPool(3);
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final AtomicBoolean recording = new AtomicBoolean(false);
    private volatile Connection connection;
    private LinearLayout root, messages, composer;
    private ScrollView scroll;
    private Spinner chats;
    private EditText input;
    private TextView status;
    private Button mic, stop, send, attachment, older, approval;
    private String image = "";
    private int before = -1, nextBefore;
    private Wave wave;
    private String selected = "";
    private final ArrayList<String> ids = new ArrayList<>(), titles = new ArrayList<>();
    private final HashSet<String> expandedThoughts = new HashSet<>();
    private final ArrayList<String> reasoningOptions = new ArrayList<>();
    private String currentReasoning = "";
    private volatile boolean foreground;
    private boolean polling, changing, destroyed, pairingPending;
    private long noticeUntil;
    private boolean chatRunning;
    private long chatRun;
    private final AtomicBoolean intervening = new AtomicBoolean(false);
    private volatile int generation;
    private volatile AudioRecord recorder;
    private Thread audioThread;
    private String micPermissionChat = "";
    private final Runnable tick = new Runnable() {
        @Override public void run() {
            if (!foreground || destroyed) return;
            if (!connection.token.isEmpty() && !polling) refresh();
            ui.postDelayed(this, 1500);
        }
    };
    private int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }
    private GradientDrawable shape(int color, int radius, int stroke) {
        GradientDrawable d = new GradientDrawable(); d.setColor(color); d.setCornerRadius(dp(radius));
        if (stroke != 0) d.setStroke(dp(1), stroke);
        return d;
    }
    private LinearLayout column() { LinearLayout l = new LinearLayout(this); l.setOrientation(LinearLayout.VERTICAL); return l; }
    private TextView label(String s, int size, int color) {
        TextView t = new TextView(this); t.setText(s); t.setTextSize(size); t.setTextColor(color); return t;
    }
    private Button button(String text) {
        Button b = new Button(this); b.setText(text); b.setAllCaps(false); b.setTextColor(TEXT);
        b.setBackground(shape(CARD, 14, BLUE)); b.setMinHeight(dp(38)); b.setMinimumHeight(dp(38)); return b;
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state); connection = new Connection(this); connection.load();
        root = column(); root.setBackgroundColor(BG); root.setPadding(dp(12), dp(12), dp(12), dp(10));
        LinearLayout bar = new LinearLayout(this); bar.setGravity(Gravity.CENTER_VERTICAL);
        TextView title = label("Maya Mobile", 23, TEXT); title.setTypeface(Typeface.DEFAULT_BOLD);
        bar.addView(title, new LinearLayout.LayoutParams(0, -2, 1));
        Button create = button("New"); bar.addView(create); create.setOnClickListener(v -> createChat());
        Button pair = button("Pair"); bar.addView(pair); pair.setOnClickListener(v -> pairing());
        Button details = button("Details"); bar.addView(details); details.setOnClickListener(v -> details());
        root.addView(bar);
        chats = new Spinner(this); chats.setBackground(shape(CARD, 12, BLUE));
        root.addView(chats, new LinearLayout.LayoutParams(-1, dp(44)));
        chats.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            public void onNothingSelected(AdapterView<?> a) {}
            public void onItemSelected(AdapterView<?> a, View v, int pos, long id) {
                if (!changing && pos < ids.size() && !ids.get(pos).equals(selected)) {
                    selected = ids.get(pos); before = -1; generation++; chatRunning = false; chatRun = 0;
                    stop.setEnabled(false); send.setText("Send"); showMessages(new JSONArray()); refresh();
                }
            }
        });
        older = button("Older messages"); root.addView(older); older.setEnabled(false);
        older.setOnClickListener(v -> { before = before < 0 ? nextBefore : -1; generation++; refresh(); });
        scroll = new ScrollView(this); messages = column(); messages.setPadding(0, dp(10), 0, dp(10)); scroll.addView(messages);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        approval = button("Review pending tool request"); approval.setVisibility(View.GONE); root.addView(approval);
        approval.setOnClickListener(v -> reviewApproval());
        status = label("Pair with Maya Win-Manager to begin.", 13, MUTED); root.addView(status);
        composer = column(); composer.setPadding(dp(10), dp(8), dp(10), dp(8)); composer.setBackground(shape(CARD, 20, BLUE));
        input = new EditText(this); input.setTextColor(TEXT); input.setHintTextColor(MUTED); input.setHint("Ask anything");
        input.setBackgroundColor(Color.TRANSPARENT); input.setTextSize(16); input.setMinLines(1); input.setMaxLines(5);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
        composer.addView(input, new LinearLayout.LayoutParams(-1, -2));
        wave = new Wave(); wave.setVisibility(View.GONE); composer.addView(wave, new LinearLayout.LayoutParams(-1, dp(30)));
        LinearLayout tools = new LinearLayout(this); tools.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        mic = button("Mic"); mic.setContentDescription("Dictate with local Whisper on the paired PC");
        stop = button("Stop"); send = button("Send");
        attachment = button("+ Image"); tools.addView(attachment); tools.addView(mic); tools.addView(stop); tools.addView(send); composer.addView(tools);
        attachment.setOnClickListener(v -> {
            if (!image.isEmpty()) { image = ""; attachment.setText("+ Image"); return; }
            Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("image/*").addCategory(Intent.CATEGORY_OPENABLE);
            startActivityForResult(pick, 2);
        });
        mic.setOnClickListener(v -> microphone()); stop.setOnClickListener(v -> stopCurrent());
        send.setOnClickListener(v -> {
            if (chatRunning) interruptAndSend(input.getText().toString().trim());
            else action("send", input.getText().toString().trim());
        });
        root.addView(composer); setContentView(root);
    }
    @Override protected void onResume() {
        super.onResume(); foreground = true; ui.removeCallbacks(tick); ui.post(tick); resumeMicrophone();
    }
    @Override protected void onPause() {
        foreground = false; ui.removeCallbacks(tick); recording.set(false);
        super.onPause();
    }
    @Override protected void onDestroy() { destroyed = true; network.shutdownNow(); super.onDestroy(); }
    private void notice(String message) {
        if (destroyed) return;
        status.setText(message); noticeUntil = android.os.SystemClock.elapsedRealtime() + 15000;
    }
    private void error(Exception e) { notice(e.getMessage() == null ? "Connection failed." : e.getMessage()); }
    private JSONObject op(String operation) throws Exception { return new JSONObject().put("op", operation); }
    private void refresh() {
        if (connection.token.isEmpty() || polling) return;
        polling = true; final String id = selected; final int seq = generation, pageBefore = before;
        network.execute(() -> {
            try {
                JSONObject list = connection.request(op("list"));
                JSONObject history = id.isEmpty() ? null : connection.request(op("history").put("id", id).put("before", pageBefore));
                if (history != null && history.has("error")) throw new Exception(history.optString("error"));
                ui.post(() -> {
                    if (destroyed) return;
                    polling = false;
                    if (seq != generation) return;
                    JSONArray arr = list.optJSONArray("chats");
                    ArrayList<String> newIds = new ArrayList<>(), newTitles = new ArrayList<>();
                    if (arr != null) for (int i = 0; i < arr.length(); i++) {
                        JSONObject item = arr.optJSONObject(i); if (item == null) continue;
                        newIds.add(item.optString("id")); newTitles.add(item.optString("title", "Chat"));
                    }
                    if (!ids.equals(newIds) || !titles.equals(newTitles)) {
                        changing = true; ids.clear(); ids.addAll(newIds); titles.clear(); titles.addAll(newTitles);
                        ArrayAdapter<String> adapter = new ArrayAdapter<>(this, android.R.layout.simple_spinner_item, titles);
                        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item); chats.setAdapter(adapter);
                        int index = ids.indexOf(selected);
                        if (index < 0 && !ids.isEmpty()) { selected = ids.get(0); generation++; index = 0; }
                        if (index >= 0) chats.setSelection(index);
                        changing = false;
                    }
                    if (history != null) {
                        currentReasoning = history.optString("reasoning"); reasoningOptions.clear();
                        JSONArray choices = history.optJSONArray("reasoning_options");
                        if (choices != null) for (int i = 0; i < choices.length(); i++) reasoningOptions.add(choices.optString(i));
                        nextBefore = history.optInt("before", 0);
                        older.setText(pageBefore < 0 ? "Older messages" : "Back to latest");
                        older.setEnabled(pageBefore >= 0 || nextBefore > 0);
                        showMessages(history.optJSONArray("messages"));
                        chatRunning = history.optBoolean("running"); chatRun = history.optLong("run", 0);
                        stop.setEnabled(chatRunning); send.setText(chatRunning ? "Interrupt & send" : "Send");
                        approval.setVisibility(history.optBoolean("approval_pending") ? View.VISIBLE : View.GONE);
                    }
                    if (android.os.SystemClock.elapsedRealtime() >= noticeUntil)
                        status.setText("Connected to Maya Win-Manager");
                });
            } catch (Exception e) { ui.post(() -> { polling = false; error(e); }); }
        });
    }
    private String rendered = "";
    private String preview(JSONObject message, String field) {
        String head = message.optString(field, ""), tail = message.optString(field + "_tail", "");
        long length = message.optLong(field + "_size", head.getBytes(java.nio.charset.StandardCharsets.UTF_8).length);
        int headBytes = head.getBytes(java.nio.charset.StandardCharsets.UTF_8).length;
        int tailBytes = tail.getBytes(java.nio.charset.StandardCharsets.UTF_8).length;
        return length > headBytes ? head + (length > headBytes + tailBytes ? "\n…\n" : "") + tail : head;
    }
    private void showMessages(JSONArray arr) {
        String signature = arr == null ? "" : arr.toString();
        if (signature.equals(rendered)) return; rendered = signature;
        boolean follow = scroll.getChildAt(0).getHeight() - scroll.getHeight() - scroll.getScrollY() < dp(50);
        messages.removeAllViews();
        if (arr != null) for (int i = 0; i < arr.length(); i++) {
            JSONObject o = arr.optJSONObject(i); if (o == null) continue;
            LinearLayout card = column(); card.setPadding(dp(12), dp(10), dp(12), dp(10));
            boolean user = "user".equals(o.optString("role")); card.setBackground(shape(user ? 0xff232943 : CARD, 16, 0xff34486c));
            card.addView(label(user ? "You" : "Maya", 13, BLUE));
            String thought = preview(o, "reasoning");
            if (!thought.isEmpty()) {
                final String key = selected + ":" + o.optInt("index", i);
                Button show = button(expandedThoughts.contains(key) ? "Hide thoughts" : "Show thoughts");
                TextView reasoning = label(thought, 14, MUTED); reasoning.setTextIsSelectable(true);
                reasoning.setVisibility(expandedThoughts.contains(key) ? View.VISIBLE : View.GONE);
                show.setOnClickListener(v -> {
                    boolean open = expandedThoughts.add(key);
                    if (!open) expandedThoughts.remove(key);
                    reasoning.setVisibility(open ? View.VISIBLE : View.GONE);
                    show.setText(open ? "Hide thoughts" : "Show thoughts");
                });
                card.addView(show); card.addView(reasoning);
            }
            TextView body = label(preview(o, "text"), 16, TEXT); body.setTextIsSelectable(true); card.addView(body);
            long textSize = o.optLong("text_size", 0), reasoningSize = o.optLong("reasoning_size", 0);
            if (textSize > o.optString("text", "").getBytes(java.nio.charset.StandardCharsets.UTF_8).length ||
                reasoningSize > o.optString("reasoning", "").getBytes(java.nio.charset.StandardCharsets.UTF_8).length) {
                final String chat = selected;
                final int index = o.optInt("index", i);
                Button full = button("Read full message");
                full.setOnClickListener(v -> fullMessage(chat, index, textSize, reasoningSize)); card.addView(full);
            }
            for (int j = 0; j < Math.min(4, o.optInt("images")); j++) {
                final int messageIndex = o.optInt("index"), imageIndex = j;
                Button show = button("View image " + (j + 1));
                show.setOnClickListener(v -> showImage(messageIndex, imageIndex)); card.addView(show);
            }
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2); p.bottomMargin = dp(8); messages.addView(card, p);
        }
        if (follow || arr == null || arr.length() < 2) scroll.post(() -> scroll.fullScroll(View.FOCUS_DOWN));
    }
    private void fullMessage(String chat, int index, long textSize, long reasoningSize) {
        LinearLayout box = column(); box.setPadding(dp(16), dp(12), dp(16), dp(8));
        TextView content = label("Loading…", 16, TEXT); content.setTextIsSelectable(true);
        ScrollView pane = new ScrollView(this); pane.addView(content);
        box.addView(pane, new LinearLayout.LayoutParams(-1, dp(360)));
        LinearLayout controls = new LinearLayout(this);
        Button previous = button("Previous"), next = button("Next");
        controls.addView(previous); controls.addView(next); box.addView(controls);
        AlertDialog dialog = new AlertDialog.Builder(this).setTitle("Full message")
            .setView(box).setPositiveButton("Close", null).create();
        ArrayList<long[]> positions = new ArrayList<>(); positions.add(new long[]{0, 0});
        class Pages {
            String revision = "";
            void load() {
                final long[] at = positions.get(positions.size() - 1);
                final String expected = revision;
                previous.setEnabled(false); next.setEnabled(false);
                network.execute(() -> {
                    try {
                        JSONObject page = connection.request(op("text_page").put("id", chat).put("index", index)
                            .put("text_size", textSize).put("reasoning_size", reasoningSize)
                            .put("text_offset", at[0]).put("reasoning_offset", at[1]).put("revision", expected));
                        if (page.has("error")) throw new Exception(page.optString("error"));
                        ui.post(() -> {
                            if (destroyed || !dialog.isShowing()) return;
                            revision = page.optString("revision");
                            String thought = page.optString("reasoning", ""), body = page.optString("text", "");
                            content.setText((thought.isEmpty() ? "" : "Thinking\n" + thought + "\n\n") + body);
                            pane.scrollTo(0, 0); previous.setEnabled(positions.size() > 1);
                            long t = page.optLong("text_offset"), r = page.optLong("reasoning_offset");
                            next.setEnabled(t < textSize || r < reasoningSize);
                            next.setOnClickListener(v -> { positions.add(new long[]{t, r}); load(); });
                        });
                    } catch (Exception e) {
                        ui.post(() -> { if (!destroyed && dialog.isShowing()) {
                            content.setText(e.getMessage() == null ? "Could not load message." : e.getMessage());
                            previous.setEnabled(positions.size() > 1);
                        }});
                    }
                });
            }
        }
        Pages pages = new Pages();
        previous.setOnClickListener(v -> { if (positions.size() > 1) { positions.remove(positions.size() - 1); pages.load(); } });
        dialog.show(); pages.load();
    }
    private void interruptAndSend(String text) {
        if (selected.isEmpty() || (text.isEmpty() && image.isEmpty()) || !intervening.compareAndSet(false, true)) return;
        final String id = selected, attached = image;
        final long run = chatRun;
        final int seq = generation;
        send.setEnabled(false); input.setEnabled(false); attachment.setEnabled(false); mic.setEnabled(false);
        status.setText("Stopping the current reply…");
        network.execute(() -> {
            try {
                JSONObject stopped = connection.request(op("interrupt").put("id", id).put("run", run));
                if (stopped.has("error")) throw new Exception(stopped.optString("error"));
                boolean ready = false;
                long deadline = android.os.SystemClock.elapsedRealtime() + 90000;
                while (android.os.SystemClock.elapsedRealtime() < deadline && foreground && generation == seq) {
                    JSONObject history = connection.request(op("history").put("id", id), 10000);
                    if (history.has("error")) throw new Exception(history.optString("error"));
                    Intervention.Next next = Intervention.next(run, history.optLong("run", 0), history.optBoolean("running"));
                    if (next == Intervention.Next.CHANGED) throw new Exception("The chat changed. Your draft was preserved.");
                    if (next == Intervention.Next.SEND) { ready = true; break; }
                    Thread.sleep(750);
                }
                if (!ready || !foreground || generation != seq)
                    throw new Exception("Follow-up not sent. Check the chat and your draft.");
                JSONObject result = connection.request(op("followup").put("id", id).put("run", run)
                    .put("text", text).put("image", attached));
                if (result.has("error")) throw new Exception(result.optString("error"));
                ui.post(() -> {
                    intervening.set(false);
                    if (destroyed) return;
                    finishIntervention();
                    if (selected.equals(id) && input.getText().toString().trim().equals(text) && image.equals(attached)) {
                        input.setText(""); image = ""; attachment.setText("+ Image"); before = -1; generation++;
                    }
                    refresh();
                });
            } catch (Exception e) {
                ui.post(() -> {
                    intervening.set(false);
                    if (!destroyed) { finishIntervention(); error(e); }
                });
            }
        });
    }
    private void finishIntervention() {
        send.setEnabled(true); input.setEnabled(true); attachment.setEnabled(true); mic.setEnabled(true);
    }
    private void stopCurrent() {
        if (!chatRunning || selected.isEmpty() || chatRun <= 0) return;
        final String id = selected; final long run = chatRun;
        stop.setEnabled(false); status.setText("Stopping the current reply…");
        network.execute(() -> {
            try {
                JSONObject result = connection.request(op("stop").put("id", id).put("run", run), 10000);
                if (result.has("error")) throw new Exception(result.optString("error"));
                ui.post(() -> { if (!destroyed) refresh(); });
            } catch (Exception e) { ui.post(() -> { if (!destroyed) { stop.setEnabled(true); error(e); } }); }
        });
    }
    private void action(String operation, String text) {
        if (selected.isEmpty() || ("send".equals(operation) && text.isEmpty() && image.isEmpty())) return;
        final String id = selected; status.setText("Sending request…");
        final String attached = image;
        network.execute(() -> {
            try {
                JSONObject response = connection.request(op(operation).put("id", id).put("text", text)
                    .put("image", "send".equals(operation) ? attached : ""));
                if (response.has("error")) throw new Exception(response.optString("error"));
                ui.post(() -> {
                    if (destroyed) return;
                    if ("send".equals(operation) && input.getText().toString().trim().equals(text)) {
                        input.setText(""); if (image.equals(attached)) { image = ""; attachment.setText("+ Image"); }
                        before = -1; generation++;
                    }
                    refresh();
                });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    private void createChat() {
        if (connection.token.isEmpty()) { status.setText("Pair with Win-Manager first."); return; }
        network.execute(() -> {
            try {
                JSONObject reply = connection.request(op("new"));
                if (reply.has("error")) throw new Exception(reply.optString("error"));
                ui.post(() -> { selected = reply.optString("id"); before = -1; generation++; refresh(); });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    private void reviewApproval() {
        final String id = selected;
        if (id.isEmpty()) return;
        approval.setEnabled(false);
        network.execute(() -> {
            try {
                JSONObject review = connection.request(op("approval").put("id", id));
                if (review.has("error")) throw new Exception(review.optString("error"));
                String nonce = review.getString("nonce");
                String details = review.getString("tool") + "\n" + review.optString("reason") + "\n\n" + review.getString("arguments");
                ui.post(() -> {
                    if (destroyed) return;
                    approval.setEnabled(true);
                    if (!selected.equals(id)) return;
                    new AlertDialog.Builder(this).setTitle("Review tool request once").setMessage(details)
                        .setNegativeButton("Deny", (d, w) -> decideApproval(id, nonce, false))
                        .setPositiveButton("Allow once", (d, w) -> decideApproval(id, nonce, true))
                        .setNeutralButton("Cancel", null).show();
                });
            } catch (Exception e) { ui.post(() -> { approval.setEnabled(true); error(e); refresh(); }); }
        });
    }
    private void decideApproval(String id, String nonce, boolean allow) {
        network.execute(() -> {
            try {
                JSONObject result = connection.request(op("approve").put("id", id).put("nonce", nonce).put("allow", allow));
                if (result.has("error")) throw new Exception(result.optString("error"));
                ui.post(this::refresh);
            } catch (Exception e) { ui.post(() -> { error(e); refresh(); }); }
        });
    }
    private void details() {
        if (connection.token.isEmpty()) { status.setText("Pair with Win-Manager first."); return; }
        new AlertDialog.Builder(this).setTitle("Chat details")
            .setItems(new String[]{"Monitor, models and usage", "Reasoning · " + (currentReasoning.isEmpty() ? "unavailable" : currentReasoning), "Plugins and skills"},
                (dialog, which) -> { if (which == 0) overview(); else if (which == 1) reasoning(); else skills(); }).show();
    }
    private void skills() {
        status.setText("Loading plugins and skills…");
        network.execute(() -> {
            try {
                JSONObject response = connection.request(op("skills"));
                if (response.has("error")) throw new Exception(response.optString("error"));
                JSONArray cards = response.getJSONArray("cards");
                ui.post(() -> {
                    if (destroyed || !foreground) return;
                    status.setText("Connected to Maya Win-Manager");
                    LinearLayout list = column();
                    list.setPadding(dp(12), dp(8), dp(12), dp(8));
                    for (int i = 0; i < cards.length(); i++) {
                        JSONObject card = cards.optJSONObject(i); if (card == null) continue;
                        String id = card.optString("id"), kind = card.optString("kind");
                        String title = card.optString("title"), description = card.optString("description");
                        if ("Skill".equals(kind)) {
                            CheckBox box = new CheckBox(this);
                            box.setText(title + "\n" + description); box.setTextColor(TEXT);
                            box.setChecked(card.optBoolean("enabled"));
                            box.setOnClickListener(v -> {
                                boolean enabled = box.isChecked(); box.setEnabled(false);
                                network.execute(() -> {
                                    try {
                                        JSONObject result = connection.request(op("skill_set").put("name", id).put("enabled", enabled));
                                        if (result.has("error")) throw new Exception(result.optString("error"));
                                        ui.post(() -> box.setEnabled(true));
                                    } catch (Exception e) {
                                        ui.post(() -> { box.setChecked(!enabled); box.setEnabled(true); error(e); });
                                    }
                                });
                            });
                            list.addView(box);
                        } else {
                            TextView item = label(kind + " · " + title + " · " +
                                (card.optBoolean("enabled") ? "ON" : "OFF") + "\n" + description +
                                "\nConfigure this capability on the PC.", 14, MUTED);
                            item.setPadding(dp(8), dp(10), dp(8), dp(10)); list.addView(item);
                        }
                    }
                    ScrollView pane = new ScrollView(this); pane.addView(list);
                    new AlertDialog.Builder(this).setTitle("Plugins and skills").setView(pane)
                        .setPositiveButton("Close", null).show();
                });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    private void reasoning() {
        if (selected.isEmpty() || reasoningOptions.isEmpty()) { status.setText("Open a chat first."); return; }
        final String id = selected;
        String[] choices = reasoningOptions.toArray(new String[0]);
        new AlertDialog.Builder(this).setTitle("Reasoning for this chat")
            .setSingleChoiceItems(choices, reasoningOptions.indexOf(currentReasoning), (dialog, which) -> {
                dialog.dismiss();
                network.execute(() -> {
                    try {
                        JSONObject reply = connection.request(op("reasoning").put("id", id).put("effort", choices[which]));
                        if (reply.has("error")) throw new Exception(reply.optString("error"));
                        ui.post(() -> { if (selected.equals(id)) { currentReasoning = choices[which]; refresh(); } });
                    } catch (Exception e) { ui.post(() -> error(e)); }
                });
            }).setNegativeButton("Cancel", null).show();
    }
    private String metric(JSONObject o, String key) {
        return o == null || o.isNull(key) ? "—" : o.optString(key, "—");
    }
    private void overview() {
        status.setText("Loading Manager overview…");
        network.execute(() -> {
            try {
                JSONObject o = connection.request(op("overview"));
                if (o.has("error")) throw new Exception(o.optString("error"));
                StringBuilder text = new StringBuilder("MAYA\n");
                text.append(o.optBoolean("online") ? "Connected" : "Offline").append(" · ").append(metric(o, "version"))
                    .append("\nModel  ").append(metric(o, "model")).append("\nContext  ").append(metric(o, "context"))
                    .append("\nState  ").append(metric(o, "state")).append(" · active ").append(metric(o, "active"))
                    .append(" · queued ").append(metric(o, "queued")).append("\nDecode  ").append(metric(o, "decode_tok_s"))
                    .append(" tok/s\nPrefill  ").append(metric(o, "prefill_tok_s")).append(" tok/s\n\nMODELS\n");
                JSONArray models = o.optJSONArray("models");
                if (models != null) for (int i = 0; i < models.length(); i++) {
                    JSONObject m = models.optJSONObject(i); if (m == null) continue;
                    text.append(m.optBoolean("running") ? "● " : "○ ").append(metric(m, "name"))
                        .append(" · ").append(metric(m, "quant")).append('\n');
                }
                text.append("\nGPU\n"); JSONArray gpus = o.optJSONArray("gpus");
                if (gpus != null) for (int i = 0; i < gpus.length(); i++) {
                    JSONObject g = gpus.optJSONObject(i); if (g == null) continue;
                    text.append("GPU ").append(metric(g, "index")).append(" · ").append(metric(g, "name"));
                    if (!g.isNull("util")) text.append(" · ").append(metric(g, "util"))
                        .append("% · ").append(metric(g, "temp_c")).append(" °C · ").append(metric(g, "power_w")).append(" W");
                    if (!g.isNull("used_bytes") && !g.isNull("total_bytes")) text.append(" · ")
                        .append(String.format(java.util.Locale.US, "%.1f / %.1f GiB", g.optDouble("used_bytes") / 1073741824.0, g.optDouble("total_bytes") / 1073741824.0));
                    text.append('\n');
                }
                JSONObject memory = o.optJSONObject("memory");
                text.append("\nMEMORY\nRAM ").append(metric(memory, "used_bytes")).append(" / ").append(metric(memory, "total_bytes"))
                    .append(" bytes · expert RAM ").append(metric(memory, "expert_ram_gb")).append(" GB · disk ")
                    .append(metric(memory, "expert_disk_gb")).append(" GB");
                JSONObject u = o.optJSONObject("usage");
                text.append("\nUSAGE · ").append(metric(o, "period")).append("\nRead ").append(metric(u, "read"))
                    .append(" · cached ").append(metric(u, "cached")).append(" · written ").append(metric(u, "written"))
                    .append("\nRequests ").append(metric(u, "requests")).append(" · saved USD ").append(metric(u, "saved_usd"));
                ui.post(() -> { if (!destroyed) { status.setText("Connected to Maya Win-Manager");
                    TextView view = label(text.toString(), 15, TEXT); view.setPadding(dp(20), dp(12), dp(20), dp(12));
                    ScrollView pane = new ScrollView(this); pane.addView(view);
                    new AlertDialog.Builder(this).setTitle("Manager overview").setView(pane).setPositiveButton("Close", null).show(); } });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    private void showImage(int index, int imageIndex) {
        final String id = selected;
        network.execute(() -> {
            try {
                JSONObject reply = connection.request(op("image").put("id", id).put("index", index).put("image_index", imageIndex));
                if (reply.has("error")) throw new Exception(reply.optString("error"));
                byte[] bytes = Base64.decode(reply.getString("image"), Base64.NO_WRAP);
                BitmapFactory.Options opts = new BitmapFactory.Options(); opts.inJustDecodeBounds = true;
                BitmapFactory.decodeByteArray(bytes, 0, bytes.length, opts);
                if (opts.outWidth <= 0 || opts.outHeight <= 0) throw new Exception("Unsupported image.");
                int sample = 1; while (opts.outWidth / sample > 1600 || opts.outHeight / sample > 1600) sample *= 2;
                opts.inJustDecodeBounds = false; opts.inSampleSize = sample;
                Bitmap bitmap = BitmapFactory.decodeByteArray(bytes, 0, bytes.length, opts);
                if (bitmap == null) throw new Exception("Image could not be decoded.");
                ui.post(() -> {
                    if (destroyed) return;
                    ImageView view = new ImageView(this); view.setAdjustViewBounds(true); view.setImageBitmap(bitmap);
                    new AlertDialog.Builder(this).setView(view).setPositiveButton("Close", null).show();
                });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == 22) {
            if (result == RESULT_OK && data != null) pairFromQr(data.getStringExtra("pairing"));
            return;
        }
        if (request != 2 || result != RESULT_OK || data == null || data.getData() == null) return;
        final Uri uri = data.getData();
        network.execute(() -> {
            try {
                BitmapFactory.Options opts = new BitmapFactory.Options(); opts.inJustDecodeBounds = true;
                try (java.io.InputStream in = getContentResolver().openInputStream(uri)) { BitmapFactory.decodeStream(in, null, opts); }
                if (opts.outWidth <= 0 || opts.outHeight <= 0) throw new Exception("Unsupported image.");
                int sample = 1; while (opts.outWidth / sample > 1600 || opts.outHeight / sample > 1600) sample *= 2;
                opts.inJustDecodeBounds = false; opts.inSampleSize = sample;
                Bitmap bmp;
                try (java.io.InputStream in = getContentResolver().openInputStream(uri)) { bmp = BitmapFactory.decodeStream(in, null, opts); }
                if (bmp == null) throw new Exception("Could not decode image.");
                ByteArrayOutputStream out = new ByteArrayOutputStream();
                for (int quality = 90; quality >= 35; quality -= 10) {
                    out.reset(); bmp.compress(Bitmap.CompressFormat.JPEG, quality, out);
                    if (out.size() <= 450000) break;
                }
                bmp.recycle();
                if (out.size() > 450000) throw new Exception("Image exceeds the 450 KB limit.");
                final String encoded = Base64.encodeToString(out.toByteArray(), Base64.NO_WRAP);
                ui.post(() -> { image = encoded; attachment.setText("Image ×"); status.setText("Image attached. Tap Image × to remove."); });
            } catch (Exception e) { ui.post(() -> error(e)); }
        });
    }
    private void pairing() {
        if (pairingPending) { status.setText("Pairing is already in progress."); return; }
        LinearLayout box = column(); box.setPadding(dp(16), 0, dp(16), 0);
        EditText host = field(box, "PC LAN IPv4", connection.host);
        EditText port = field(box, "Port", connection.port == 0 ? "" : String.valueOf(connection.port));
        EditText pin = field(box, "SHA-256 fingerprint", connection.pin);
        EditText code = field(box, "One-time pairing code", "");
        new AlertDialog.Builder(this).setTitle("Pair with Win-Manager").setView(box)
            .setMessage("Copy the details shown under Settings → Companion on the PC. Verify the fingerprint directly on that PC.")
            .setPositiveButton("Pair", (dialog, which) -> {
                try {
                    // Keep the existing pairing until the replacement has been authenticated and saved.
                    Connection candidate = new Connection(this);
                    candidate.endpoint(host.getText().toString().trim(), Integer.parseInt(port.getText().toString().trim()), pin.getText().toString().trim());
                    String pairingCode = code.getText().toString().trim();
                    pairingPending = true; status.setText("Pairing…");
                    network.execute(() -> {
                        try {
                            JSONObject reply = candidate.request(op("pair").put("code", pairingCode));
                            candidate.token = reply.getString("token");
                            ui.post(() -> {
                                pairingPending = false;
                                if (destroyed) return;
                                try {
                                    candidate.save(); connection = candidate;
                                    selected = ""; ids.clear(); titles.clear(); before = -1; generation++;
                                    showMessages(new JSONArray()); notice("Paired."); refresh();
                                } catch (Exception e) { error(e); }
                            });
                        } catch (Exception e) { ui.post(() -> { pairingPending = false; error(e); }); }
                    });
                } catch (Exception e) { pairingPending = false; error(e); }
            }).setNegativeButton("Cancel", null)
            .setNeutralButton("Scan QR", (dialog, which) -> startActivityForResult(new Intent(this, PairQrActivity.class), 22))
            .show();
    }
    private void pairFromQr(String payload) {
        if (pairingPending) return;
        try {
            PairingQr qr = PairingQr.parse(payload);
            Connection candidate = new Connection(this);
            candidate.endpoint(qr.host, qr.port, qr.pin);
            pairingPending = true; status.setText("Pairing…");
            network.execute(() -> {
                try {
                    JSONObject reply = candidate.request(op("pair").put("code", qr.code));
                    candidate.token = reply.getString("token");
                    ui.post(() -> {
                        pairingPending = false;
                        if (destroyed) return;
                        try {
                            candidate.save(); connection = candidate;
                            selected = ""; ids.clear(); titles.clear(); before = -1; generation++;
                            showMessages(new JSONArray()); notice("Paired."); refresh();
                        } catch (Exception e) { error(e); }
                    });
                } catch (Exception e) { ui.post(() -> { pairingPending = false; error(e); }); }
            });
        } catch (Exception e) { error(e); }
    }
    private EditText field(LinearLayout parent, String hint, String value) {
        EditText e = new EditText(this); e.setSingleLine(true); e.setHint(hint); e.setText(value); parent.addView(e); return e;
    }
    private void microphone() {
        if (recording.get()) { recording.set(false); return; }
        if (connection.token.isEmpty()) { status.setText("Pair first, then configure Whisper on the PC."); return; }
        if (selected.isEmpty()) { status.setText("Open a chat before dictating."); return; }
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
            micPermissionChat = selected;
            requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, 1); return;
        }
        final String recordingChat = selected;
        recording.set(true); mic.setText("Finish"); wave.setVisibility(View.VISIBLE);
        audioThread = new Thread(() -> {
            ByteArrayOutputStream pcm = new ByteArrayOutputStream();
            try {
                int min = AudioRecord.getMinBufferSize(16000, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT);
                if (min <= 0) throw new Exception("Microphone format is unavailable.");
                AudioRecord r = new AudioRecord(MediaRecorder.AudioSource.VOICE_RECOGNITION, 16000,
                    AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, Math.max(min, 4096));
                recorder = r;
                try {
                    if (r.getState() != AudioRecord.STATE_INITIALIZED) throw new Exception("Microphone initialization failed.");
                    r.startRecording(); byte[] buf = new byte[2048];
                    while (recording.get() && pcm.size() + buf.length <= 640000) {
                        int n = r.read(buf, 0, buf.length);
                        if (n <= 0) throw new Exception("Microphone read failed.");
                        pcm.write(buf, 0, n); int peak = 0;
                        for (int i = 0; i + 1 < n; i += 2) peak = Math.max(peak, Math.abs((short)((buf[i] & 255) | buf[i+1] << 8)));
                        final float level = peak / 32768f; ui.post(() -> wave.level(level));
                    }
                    r.stop();
                } finally { recorder = null; r.release(); }
                recording.set(false);
                if (pcm.size() < 8000 || !foreground) throw new Exception("Recording was too short or cancelled.");
                byte[] audio = wav(pcm.toByteArray());
                ui.post(() -> { mic.setText("Mic"); wave.setVisibility(View.GONE); status.setText("Transcribing on the PC…"); });
                network.execute(() -> {
                    try {
                        JSONObject answer = connection.request(op("transcribe").put("audio", Base64.encodeToString(audio, Base64.NO_WRAP)));
                        if (answer.has("error")) throw new Exception(answer.optString("error"));
                        ui.post(() -> { if (!destroyed) {
                            if (!recordingChat.equals(selected)) { status.setText("Chat changed. Please dictate again in the intended chat."); return; }
                            input.append((input.length() == 0 ? "" : " ") + answer.optString("text"));
                            status.setText("Review the transcription before sending.");
                        } });
                    } catch (Exception e) { ui.post(() -> error(e)); }
                    finally { java.util.Arrays.fill(audio, (byte)0); }
                });
            } catch (Exception e) {
                recording.set(false); ui.post(() -> { mic.setText("Mic"); wave.setVisibility(View.GONE); error(e); });
            }
        }, "Maya microphone"); audioThread.start();
    }
    @Override public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(request, permissions, results);
        if (request != 1) return;
        if (results.length == 0 || results[0] != PackageManager.PERMISSION_GRANTED) {
            micPermissionChat = ""; notice("Microphone permission was denied."); return;
        }
        resumeMicrophone();
    }
    private void resumeMicrophone() {
        if (!foreground || micPermissionChat.isEmpty() ||
            checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) return;
        String chat = micPermissionChat; micPermissionChat = "";
        if (!destroyed && chat.equals(selected) && !connection.token.isEmpty()) microphone();
    }
    static byte[] wav(byte[] pcm) {
        ByteBuffer b = ByteBuffer.allocate(44 + pcm.length).order(ByteOrder.LITTLE_ENDIAN);
        b.put("RIFF".getBytes(java.nio.charset.StandardCharsets.US_ASCII)).putInt(36 + pcm.length)
         .put("WAVEfmt ".getBytes(java.nio.charset.StandardCharsets.US_ASCII)).putInt(16)
         .putShort((short)1).putShort((short)1).putInt(16000).putInt(32000).putShort((short)2).putShort((short)16)
         .put("data".getBytes(java.nio.charset.StandardCharsets.US_ASCII)).putInt(pcm.length).put(pcm);
        return b.array();
    }
    private final class Wave extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final float[] levels = new float[32];
        Wave() { super(MainActivity.this); }
        void level(float n) { System.arraycopy(levels, 1, levels, 0, levels.length-1); levels[levels.length-1] = n; invalidate(); }
        @Override protected void onDraw(Canvas c) {
            paint.setColor(BLUE); float dx = getWidth() / (float)levels.length, mid = getHeight()/2f;
            for (int i=0; i<levels.length; i++) {
                float h = Math.max(dp(2), (float)Math.sqrt(levels[i]) * mid);
                c.drawRoundRect(i*dx+1, mid-h, (i+1)*dx-1, mid+h, dp(2), dp(2), paint);
            }
        }
    }
}
