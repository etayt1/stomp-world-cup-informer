package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.MessagingProtocol;
import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;

// This class makes the server think its working with a standard messagingprotocol but points to StompMessagingProtocol
public class StompProtocolAdapter implements MessagingProtocol<String> {
    
    private final StompMessagingProtocol<String> stompProtocol;

    public StompProtocolAdapter(StompMessagingProtocol<String> stompProtocol) {
        this.stompProtocol = stompProtocol;
    }

    @Override
    public String process(String msg) {
        stompProtocol.process(msg);
        return null; 
    }

    @Override
    public boolean shouldTerminate() {
        return stompProtocol.shouldTerminate();
    }

    public void start(int connectionId, Connections<String> connections) {
        stompProtocol.start(connectionId, connections);
    }
}