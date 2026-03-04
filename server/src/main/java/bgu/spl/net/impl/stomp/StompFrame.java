package bgu.spl.net.impl.stomp;

import java.util.HashMap;
import java.util.Map;

public class StompFrame {

    private String command;
    private Map<String, String> headers = new HashMap<>();
    private String body = "";

    public StompFrame(String command) {
        this.command = command;
    }

    public static StompFrame fromString(String msg) {
        String[] lines = msg.split("\n");
        if (lines.length == 0) return null;

        String command = lines[0].trim();
        StompFrame frame = new StompFrame(command);

        int i = 1;
        // Parse headers
        while (i < lines.length && !lines[i].isEmpty()) {
            String[] parts = lines[i].split(":", 2);
            if (parts.length == 2) {
                frame.headers.put(parts[0].trim(), parts[1].trim());
            }
            i++;
        }

        // Parse Body
        StringBuilder bodyBuilder = new StringBuilder();
        i++; // Skip the empty line
        while (i < lines.length) {
            bodyBuilder.append(lines[i]).append("\n");
            i++;
        }
        if (bodyBuilder.length() > 0) {
            frame.body = bodyBuilder.toString().trim();
        }
        
        return frame;
    }

    public String toString() {
        StringBuilder sb = new StringBuilder();
        sb.append(command).append("\n");
        for (Map.Entry<String, String> header : headers.entrySet()) {
            sb.append(header.getKey()).append(":").append(header.getValue()).append("\n");
        }
        sb.append("\n"); // Empty line between headers and body
        if (body != null && !body.isEmpty()) {
            sb.append(body);
        }
        // Note: The null terminator is added by the EncoderDecoder - not here
        return sb.toString();
    }

    public String getCommand() { return command; }
    public String getHeader(String key) { return headers.get(key); }
    public void addHeader(String key, String value) { headers.put(key, value); }
    public String getBody() { return body; }
    public void setBody(String body) { this.body = body; }

    public StompFrame(StompFrame other) {
        this.command = other.command;
        this.body = other.body;
        // Create a new HashMap containing the same data
        this.headers = new HashMap<>(other.headers);
    }
}