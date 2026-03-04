package bgu.spl.net.impl.stomp;

import bgu.spl.net.srv.Server;

public class StompServer {

    public static void main(String[] args) {
        int port = 7777;
        String serverType = "tpc";

        if (args.length >= 2) {
            port = Integer.parseInt(args[0]);
            serverType = args[1];
        }

        if (serverType.equals("tpc")) {
            new StompTPCServer(
                    port,
                    () -> new StompProtocolAdapter(new StompMessagingProtocolImpl()),
                    StompEncoderDecoder::new,
                    new bgu.spl.net.srv.ConnectionsImpl<String>()
            ).serve();

        } else if (serverType.equals("reactor")) {
            Server.reactor(
                    Runtime.getRuntime().availableProcessors(),
                    port,
                    () -> new StompProtocolAdapter(new StompMessagingProtocolImpl()),
                    StompEncoderDecoder::new
            ).serve();
        }
    }
}