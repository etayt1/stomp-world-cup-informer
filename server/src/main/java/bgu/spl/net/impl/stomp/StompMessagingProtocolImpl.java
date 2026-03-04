package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl; // Need specific methods like subscribe/unsubscribe
import bgu.spl.net.impl.data.Database;
import bgu.spl.net.impl.data.LoginStatus;
import bgu.spl.net.impl.data.User;

import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

public class StompMessagingProtocolImpl implements StompMessagingProtocol<String> {

    private int connectionId;
    private Connections<String> connections;
    private boolean shouldTerminate = false;
    private User currentUser;
    
    private final Database database = Database.getInstance();
    
    private Map<String, String> mySubscriptions = new ConcurrentHashMap<>();

    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connections = connections;
    }

    @Override
    public void process(String message) {
        StompFrame frame = StompFrame.fromString(message);
        if (frame == null) return; // Empty or distorted

        String command = frame.getCommand();

        // check errors or login requirement
        if (!command.equals("CONNECT") && currentUser == null) {
            sendError("User not logged in", "You must log in first.", null);
            return;
        }

        switch (command) {
            case "CONNECT":
                handleConnect(frame);
                break;
            case "SUBSCRIBE":
                handleSubscribe(frame);
                break;
            case "UNSUBSCRIBE":
                handleUnsubscribe(frame);
                break;
            case "SEND":
                handleSend(frame);
                break;
            case "DISCONNECT":
                handleDisconnect(frame);
                break;
            default:
                sendError("Unknown Command", "The command " + command + " is not recognized.", null);
        }
        return;
    }

    private void handleConnect(StompFrame frame) {
        String login = frame.getHeader("login");
        String passcode = frame.getHeader("passcode");
        String acceptVersion = frame.getHeader("accept-version");

        if (login == null || passcode == null || acceptVersion == null) {
            sendError("Distorted frame", "Missing headers", null);
            return;
        }

        LoginStatus status = database.login(connectionId, login, passcode);
        //LoginStatus status = LoginStatus.LOGGED_IN_SUCCESSFULLY;

        if (status == LoginStatus.LOGGED_IN_SUCCESSFULLY || status == LoginStatus.ADDED_NEW_USER) {
            this.currentUser = new User(connectionId, login, passcode);
            
            StompFrame response = new StompFrame("CONNECTED");
            response.addHeader("version", "1.2");
            connections.send(connectionId, response.toString());
        } else {
            // Handle specific login failures
            System.out.println("login failed");
            String errMsg = "Login Failed";
            String details = "";
            if (status == LoginStatus.WRONG_PASSWORD) details = "Wrong password.";
            else if (status == LoginStatus.ALREADY_LOGGED_IN) details = "User already logged in.";
            else if (status == LoginStatus.CLIENT_ALREADY_CONNECTED) details = "Client already connected.";

            sendError(errMsg, details, null);
        }
    }

    private void handleSubscribe(StompFrame frame) {
        String topic = frame.getHeader("destination");
        String subId = frame.getHeader("id");
        String receipt = frame.getHeader("receipt");

        if (topic == null || subId == null) {
            sendError("Distorted frame", "Missing destination or id header", receipt);
            return;
        }

        mySubscriptions.put(subId, topic);

        // Register in ConnectionsImpl
        if (connections instanceof ConnectionsImpl) {
            ((ConnectionsImpl<String>) connections).subscribe(topic, connectionId, subId);
        }

        if (receipt != null) {
            sendReceipt(receipt);
        }
    }

    private void handleUnsubscribe(StompFrame frame) {
        String subId = frame.getHeader("id");
        String receipt = frame.getHeader("receipt");

        if (subId == null) {
            sendError("Distorted frame", "Missing id header", receipt);
            return;
        }

        String topic = mySubscriptions.remove(subId);
        if (topic != null && connections instanceof ConnectionsImpl) {
            ((ConnectionsImpl<String>) connections).unsubscribe(topic, connectionId);
        }

        if (receipt != null) {
            sendReceipt(receipt);
        }
    }

    private void handleSend(StompFrame frame) {
        String topic = frame.getHeader("destination");
        if (topic == null) {
            sendError("Distorted frame", "Missing destination header", null);
            return;
        }
        
        // Verify user is subscribed to topic
        boolean isSubscribed = mySubscriptions.containsValue(topic);
        if (!isSubscribed) {
            sendError("Access Denied", "Client is not subscribed to topic " + topic, null);
            return;
        }

        // Construct the MESSAGE frame to broadcast
        StompFrame msgFrame = new StompFrame("MESSAGE");
        msgFrame.addHeader("destination", topic);
        msgFrame.addHeader("message-id", String.valueOf(System.currentTimeMillis())); // unique ID
        // Subscription ID will be added by ConnectionsImpl per client 
        String body = frame.getBody();
        msgFrame.setBody(body);

        int startFile = body.indexOf("file: ") + "file: ".length();
        int endFile = body.indexOf("\n", startFile);
        String file = body.substring(startFile, endFile);

        int startUser = body.indexOf("user: ") + "user: ".length();
        int endUser = body.indexOf("\n", startUser);
        String user = body.substring(startUser, endUser);

        database.trackFileUpload(user, file, topic);

        // Send to channel
        connections.send(topic, msgFrame.toString());
        
        // Handle receipt if requested
        String receipt = frame.getHeader("receipt");
        if (receipt != null) {
            sendReceipt(receipt);
        }
    }

    private void handleDisconnect(StompFrame frame) {
        String receipt = frame.getHeader("receipt");
        if (receipt != null) {
            sendReceipt(receipt);
        }
        
        database.logout(connectionId);
        shouldTerminate = true;
        connections.disconnect(connectionId);
    }

    private void sendReceipt(String receiptId) {
        StompFrame receipt = new StompFrame("RECEIPT");
        receipt.addHeader("receipt-id", receiptId);
        connections.send(connectionId, receipt.toString());
    }

    private void sendError(String message, String description, String receiptId) {
        StompFrame error = new StompFrame("ERROR");
        if (receiptId != null) {
            error.addHeader("receipt-id", receiptId);
        }
        error.addHeader("message", message);
        error.setBody("The message:\n-----\n" + description + "\n-----\n");
        System.out.println("error sent");
        connections.send(connectionId, error.toString());
        shouldTerminate = true;
        database.logout(connectionId);
        connections.disconnect(connectionId);
    }

    @Override
    public boolean shouldTerminate() {
        return shouldTerminate;
    }
}