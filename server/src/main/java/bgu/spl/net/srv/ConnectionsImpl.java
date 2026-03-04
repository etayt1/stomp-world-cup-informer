package bgu.spl.net.srv;

import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;
import bgu.spl.net.impl.stomp.StompFrame; // Make sure imports are correct
import java.util.Map;

public class ConnectionsImpl<T> implements Connections<T> {

    private final ConcurrentHashMap<Integer, ConnectionHandler<T>> handlers = new ConcurrentHashMap<>();
    private final AtomicInteger idCounter = new AtomicInteger(0);


    private final ConcurrentHashMap<String, ConcurrentHashMap<Integer, String>> channelSubscribers = new ConcurrentHashMap<>();

    @Override
    public boolean send(int connectionId, T msg) {
        ConnectionHandler<T> handler = handlers.get(connectionId);
        if (handler != null) {
            handler.send(msg); 
            return true;
        }
        return false;
    }

    @Override
    public void send(String channel, T msg) {
        ConcurrentHashMap<Integer, String> subscribers = channelSubscribers.get(channel);

        if (subscribers != null) {
            for (Map.Entry<Integer, String> entry : subscribers.entrySet()) {
                Integer connId = entry.getKey();
                String subscriptionId = entry.getValue();

                if (msg instanceof String) {
                    StompFrame frame = StompFrame.fromString((String) msg);
                    if (frame != null) {
                        frame.addHeader("subscription", subscriptionId);
                        send(connId, (T) frame.toString());
                    }
                } 
                else if (msg instanceof StompFrame) {
                    StompFrame frame = new StompFrame((StompFrame) msg); 
                    
                    frame.addHeader("subscription", subscriptionId);
                    send(connId, (T) frame.toString());
                }
            }
        }
    }
    
    @Override
    public void disconnect(int connectionId) {
        handlers.remove(connectionId);
        
        // Remove user from all topics
        for (Map<Integer, String> subscribers : channelSubscribers.values()) {
            subscribers.remove(connectionId);
        }
    }

    public int add(ConnectionHandler<T> handler) {
        int id = idCounter.getAndIncrement();
        handlers.put(id, handler);
        return id;
    }

    public void subscribe(String channel, int connectionId, String subscriptionId) {
        channelSubscribers.computeIfAbsent(channel, k -> new ConcurrentHashMap<>())
                .put(connectionId, subscriptionId);
    }

    public void unsubscribe(String channel, int connectionId) {
        channelSubscribers.computeIfPresent(channel, (key, subscribers) -> {
            subscribers.remove(connectionId);
            return subscribers.isEmpty() ? null : subscribers; // clean up empty maps
        });
    }
}