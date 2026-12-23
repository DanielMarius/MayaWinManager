package org.danielmarius.maya;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Small, HTML-escaped subset of Markdown for assistant messages. */
final class ChatMarkdown {
    private static final Pattern INLINE = Pattern.compile("`[^`\\n]+`|\\*\\*[^*\\n]+\\*\\*");
    private static final Pattern HEADING = Pattern.compile("^#{1,4}\\s+");

    private static String escape(String text) {
        return text.replace("&", "&amp;").replace("<", "&lt;")
            .replace(">", "&gt;").replace("\"", "&quot;").replace("'", "&#39;");
    }

    private static String inline(String text) {
        StringBuilder out = new StringBuilder();
        Matcher m = INLINE.matcher(text);
        int end = 0;
        while (m.find()) {
            out.append(escape(text.substring(end, m.start())));
            String token = m.group();
            if (token.charAt(0) == '`')
                out.append("<tt>").append(escape(token.substring(1, token.length() - 1))).append("</tt>");
            else out.append("<b>").append(escape(token.substring(2, token.length() - 2))).append("</b>");
            end = m.end();
        }
        return out.append(escape(text.substring(end))).toString();
    }

    static String html(String text) {
        StringBuilder out = new StringBuilder();
        boolean code = false, first = true;
        for (String line : text.split("\\n", -1)) {
            if (line.trim().startsWith("```")) { code = !code; continue; }
            if (!first) out.append("<br>");
            first = false;
            if (code) {
                out.append("<tt>").append(escape(line).replace(" ", "&nbsp;").replace("\t", "&nbsp;&nbsp;&nbsp;&nbsp;")).append("</tt>");
                continue;
            }
            Matcher heading = HEADING.matcher(line);
            if (heading.find()) out.append("<big><b>").append(inline(line.substring(heading.end()))).append("</b></big>");
            else if (line.startsWith("- ") || line.startsWith("* ")) out.append("&#8226;&nbsp;").append(inline(line.substring(2)));
            else out.append(inline(line));
        }
        return out.toString();
    }
    private ChatMarkdown() {}
}
