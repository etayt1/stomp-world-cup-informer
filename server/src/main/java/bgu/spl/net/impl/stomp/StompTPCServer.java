package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.MessageEncoderDecoder;
import bgu.spl.net.api.MessagingProtocol;
import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.BaseServer;
import bgu.spl.net.srv.BlockingConnectionHandler;
import bgu.spl.net.srv.ConnectionsImpl;

import java.util.function.Supplier;

public class StompTPCServer extends BaseServer<String> {

    private final ConnectionsImpl<String> connections;

    public StompTPCServer(
            int port,
            Supplier<MessagingProtocol<String>> protocolFactory,
            Supplier<MessageEncoderDecoder<String>> encdecFactory,
            ConnectionsImpl<String> connections) {
        
        super(port, protocolFactory, encdecFactory);
        this.connections = connections;
    }

    @Override
    protected void execute(BlockingConnectionHandler<String> handler) {
        // put handler in connections and get connectionId
        int connectionId = connections.add(handler);

        // start protocol with id and connections
        StompMessagingProtocol<String> stompProtocol = (StompMessagingProtocol<String>) handler.getProtocol();
        stompProtocol.start(connectionId, connections);

        // Wrap the handler to make sure cleanup happens
        new Thread(() -> {
            try {
                handler.run(); // client loop
            } finally {
                // Remove client from map
                connections.disconnect(connectionId);
                System.out.println("Client " + connectionId + " disconnected and removed.");
            }
        }).start();
    }
}