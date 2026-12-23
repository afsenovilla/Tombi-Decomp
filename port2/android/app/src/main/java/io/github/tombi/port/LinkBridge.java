package io.github.tombi.port;

import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.URI;
import java.net.URLEncoder;
import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLSocket;
import javax.net.ssl.SSLSocketFactory;

/** The app's side of the port's link option (runtime/link.c), the same as tools/port_link.py on the PC: the game talks to
 *  this class over a loopback socket and this class to the relay (port2/link/worker.js) over a secure WebSocket; the
 *  messages pass through as they are.  Plain Java, no Android classes. */
final class LinkBridge {
    static String RELAY = "";                 // wss://host of the relay; empty: not open yet
    static final int PROTOCOL = 1, STATUS = 0x90, OFFLINE = 0, ONLINE = 1, REFUSED = 2, MAX = 1 << 14;
    static final String LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (no 0 O 1 I)

    /** The relay's own refusal: noroom, full, version */
    static final class Refused extends IOException { Refused(String why) { super(why); } }

    static String newCode() {
        SecureRandom r = new SecureRandom();
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < 6; i++) b.append(LETTERS.charAt(r.nextInt(LETTERS.length())));
        return b.toString();
    }
    /** what the player typed as a room code, null when it cannot be one */
    static String cleanCode(String s) {
        StringBuilder b = new StringBuilder();
        for (char c : s.toUpperCase(Locale.ROOT).toCharArray()) {
            if (c == ' ' || c == '-') continue;
            if (LETTERS.indexOf(c) < 0) return null;
            b.append(c);
        }
        return b.length() == 6 ? b.toString() : null;
    }
    static String hex(int bytes) {
        byte[] b = new byte[bytes];
        new SecureRandom().nextBytes(b);
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format(Locale.ROOT, "%02x", x & 255));
        return s.toString();
    }

    /** the little of RFC 6455 this needs: a client, binary messages, pings answered */
    static final class Ws {
        final Socket s;
        final DataInputStream in;
        final OutputStream out;
        final SecureRandom rnd = new SecureRandom();

        Ws(String url) throws IOException {
            URI u = URI.create(url);
            boolean tls = "wss".equals(u.getScheme());
            int port = u.getPort() > 0 ? u.getPort() : tls ? 443 : 80;
            Socket t = new Socket();
            try {
                t.connect(new InetSocketAddress(u.getHost(), port), 8000);
                t.setSoTimeout(8000);
                t.setTcpNoDelay(true);
                if (tls) {
                    SSLSocket x = (SSLSocket) ((SSLSocketFactory) SSLSocketFactory.getDefault()).createSocket(t, u.getHost(), port, true);
                    t = x;
                    x.startHandshake();
                    if (!HttpsURLConnection.getDefaultHostnameVerifier().verify(u.getHost(), x.getSession()))
                        throw new IOException("the certificate is not the relay's");
                }
                in = new DataInputStream(new java.io.BufferedInputStream(t.getInputStream()));
                out = t.getOutputStream();
                byte[] k = new byte[16];
                rnd.nextBytes(k);
                out.write(("GET " + u.getRawPath() + "?" + u.getRawQuery() + " HTTP/1.1\r\nHost: " + u.getAuthority()
                        + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + base64(k)
                        + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: tombi-port\r\n\r\n").getBytes("ISO-8859-1"));
                StringBuilder head = new StringBuilder();
                while (head.indexOf("\r\n\r\n") < 0) {
                    int c = in.read();
                    if (c < 0 || head.length() > 8192) throw new IOException("no answer from the relay");
                    head.append((char) c);
                }
                String first = head.substring(0, head.indexOf("\r\n"));
                if (!first.contains(" 101 ")) throw new IOException("the relay answered " + first);
                t.setSoTimeout(45000);        // (a ping goes out every 15 s: silence means a dead connection)
            } catch (IOException | RuntimeException e) {
                try { t.close(); } catch (IOException ignored) { }
                throw e;
            }
            s = t;
        }
        static String base64(byte[] b) {
            String a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder o = new StringBuilder();
            for (int i = 0; i < b.length; i += 3) {
                int n = b.length - i, v = (b[i] & 255) << 16 | (n > 1 ? (b[i + 1] & 255) << 8 : 0) | (n > 2 ? b[i + 2] & 255 : 0);
                o.append(a.charAt(v >> 18)).append(a.charAt(v >> 12 & 63)).append(n > 1 ? a.charAt(v >> 6 & 63) : '=').append(n > 2 ? a.charAt(v & 63) : '=');
            }
            return o.toString();
        }
        synchronized void frame(int op, byte[] d) throws IOException {
            int n = d.length, h = n < 126 ? 2 : 4;
            byte[] f = new byte[h + 4 + n], mask = new byte[4];
            rnd.nextBytes(mask);
            f[0] = (byte) (0x80 | op);
            if (n < 126) f[1] = (byte) (0x80 | n);
            else { f[1] = (byte) 0xfe; f[2] = (byte) (n >> 8); f[3] = (byte) n; }
            System.arraycopy(mask, 0, f, h, 4);
            for (int i = 0; i < n; i++) f[h + 4 + i] = (byte) (d[i] ^ mask[i & 3]);
            out.write(f);
            out.flush();
        }
        /** the next binary message (messages in several frames joined) */
        byte[] recv() throws IOException {
            ByteArrayOutputStream whole = new ByteArrayOutputStream();
            while (true) {
                int a = in.readUnsignedByte(), op = a & 15;
                long n = in.readUnsignedByte() & 127;
                if (n == 126) n = in.readUnsignedShort();
                else if (n == 127) n = in.readLong();
                if (n < 0 || n + whole.size() > MAX) throw new IOException("message too long");
                byte[] d = new byte[(int) n];
                in.readFully(d);
                if (op == 8) throw new IOException("closed by the relay");
                if (op == 9) frame(10, d);
                else if (op <= 2) {
                    whole.write(d, 0, d.length);
                    if ((a & 0x80) != 0) return whole.toByteArray();
                }
            }
        }
        void close() { try { s.close(); } catch (IOException ignored) { } }
    }

    interface Log { void line(String s); }

    final String base, token = hex(8);
    final Log log;
    final ServerSocket server;
    private final Object gameLock = new Object();
    private List<byte[]> early = new ArrayList<>();       // messages from before the game connected
    private Socket game;
    private volatile Ws ws;
    private volatile boolean done;

    LinkBridge(String code, String name, String id, Log log) throws IOException {
        base = url(code, name, id);
        this.log = log;
        server = new ServerSocket(0, 1, InetAddress.getByAddress(new byte[]{127, 0, 0, 1}));
    }
    static String url(String code, String name, String id) throws IOException {
        return RELAY + "/r/" + code + "?v=" + PROTOCOL + "&id=" + URLEncoder.encode(id, "UTF-8") + "&name=" + URLEncoder.encode(name, "UTF-8");
    }
    static Ws open(String url, byte[][] first) throws IOException {
        Ws w = new Ws(url);
        try {
            first[0] = w.recv();
            if (first[0].length > 0 && (first[0][0] & 255) == 0x80) throw new Refused(new String(first[0], 1, first[0].length - 1, "UTF-8"));
        } catch (IOException e) { w.close(); throw e; }
        return w;
    }
    /** the launcher's look at the room before the game starts: makes it, or fails with Refused / IOException */
    static void check(String code, String name, String id, boolean join) throws IOException {
        open(url(code, name, id) + (join ? "&join=1" : ""), new byte[1][]).close();
    }

    String arg() { return server.getLocalPort() + ":" + token; }

    void start() {
        run("link-relay", new Runnable() { public void run() { relayLoop(); } });
        run("link-game", new Runnable() { public void run() { gameLoop(); } });
        run("link-ping", new Runnable() { public void run() {
            while (!done) {
                sleep(15);
                Ws w = ws;
                try { if (w != null) w.frame(9, new byte[0]); } catch (IOException ignored) { }
            }
        } });
    }
    static void run(String name, Runnable r) { Thread t = new Thread(r, name); t.setDaemon(true); t.start(); }
    static void sleep(int s) { try { Thread.sleep(s * 1000L); } catch (InterruptedException ignored) { } }

    static void write(Socket g, byte[] m) throws IOException {
        byte[] f = new byte[m.length + 2];
        f[0] = (byte) m.length; f[1] = (byte) (m.length >> 8);
        System.arraycopy(m, 0, f, 2, m.length);
        g.getOutputStream().write(f);
    }
    private void toGame(byte... m) {
        synchronized (gameLock) {
            if (game == null) {
                if ((m[0] & 255) != 0x83) early.add(m);      // (the others' poses: only the newest ones matter)
                return;
            }
            try { write(game, m); } catch (IOException ignored) { }     // (gameLoop sees the end)
        }
    }
    private void relayLoop() {
        int wait = 1;
        while (!done) {
            Ws w = null;
            boolean online = false;
            try {
                byte[][] first = new byte[1][];
                w = open(base, first);
                ws = w;
                if (done) break;
                online = true;
                toGame((byte) STATUS, (byte) ONLINE);
                toGame(first[0]);
                log.line("connected");
                while (true) { toGame(w.recv()); wait = 1; }
            } catch (Refused e) {
                log.line("refused: " + e.getMessage());
                toGame((byte) STATUS, (byte) REFUSED);
            } catch (IOException | RuntimeException e) {
                if (!done) log.line("no connection: " + e);
                if (online) toGame((byte) STATUS, (byte) OFFLINE);
            }
            if (w != null) w.close();
            if (!done) sleep(wait);
            wait = Math.min(wait * 2, 15);
        }
        Ws w = ws;
        if (w != null) w.close();
    }
    private void gameLoop() {
        while (!done) {
            Socket g = null;
            try {
                g = server.accept();
                g.setTcpNoDelay(true);
                g.setSoTimeout(5000);
                DataInputStream in = new DataInputStream(new java.io.BufferedInputStream(g.getInputStream()));
                byte[] t = new byte[token.length()];
                in.readFully(t);
                if (!token.equals(new String(t, "ISO-8859-1"))) throw new IOException("not the game");
                g.setSoTimeout(0);
                synchronized (gameLock) {
                    game = g;
                    for (byte[] m : early) write(g, m);
                    early = new ArrayList<>();
                }
                while (true) {
                    int n = in.readUnsignedByte();
                    n |= in.readUnsignedByte() << 8;
                    byte[] m = new byte[n];
                    in.readFully(m);
                    Ws w = ws;
                    try { if (w != null) w.frame(2, m); } catch (IOException ignored) { }    // (relayLoop connects again)
                }
            } catch (IOException e) {
                synchronized (gameLock) { if (game == g) game = null; }
                if (g != null) try { g.close(); } catch (IOException ignored) { }
            }
        }
    }
    void close() {
        done = true;
        try { server.close(); } catch (IOException ignored) { }
        Ws w = ws;
        if (w != null) w.close();
    }

    /** alone, for tests on the PC: java ... LinkBridge URL CODE NAME ID [join] prints the --link argument and stays */
    public static void main(String[] a) throws Exception {
        RELAY = a[0];
        check(a[1], a[2], a[3], a.length > 4);
        LinkBridge b = new LinkBridge(a[1], a[2], a[3], new Log() { public void line(String s) { System.err.println("[link] " + s); } });
        b.start();
        System.out.println(b.arg());
        System.out.flush();
        Thread.sleep(Long.MAX_VALUE);
    }
}
