package com.hodareborn.client;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

final class HttpExchange {
    private static final int BUFFER_BYTES = 65536;
    private static final int READ_FAILED = -2;
    private static final int FIRST_ERROR_STATUS = 400;
    private static final String HEADER_SEPARATOR = ": ";

    final byte[] buffer = new byte[BUFFER_BYTES];
    private final HttpURLConnection connection;
    private final int status;
    private final InputStream reply;

    private HttpExchange(HttpURLConnection connection) throws IOException {
        this.connection = connection;
        status = connection.getResponseCode();
        reply = status >= FIRST_ERROR_STATUS ? connection.getErrorStream() : connection.getInputStream();
    }

    static HttpExchange open(String method, String url, String[] headers, byte[] body, int timeoutMilliseconds) {
        try {
            HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
            connection.setRequestMethod(method);
            connection.setConnectTimeout(timeoutMilliseconds);
            connection.setReadTimeout(timeoutMilliseconds);
            connection.setUseCaches(false);
            connection.setRequestProperty("Accept-Encoding", "identity");
            for (String header : headers) {
                String[] field = header.split(HEADER_SEPARATOR, 2);
                if (field.length == 2) connection.setRequestProperty(field[0], field[1]);
            }
            if (body != null) send(connection, body);
            return new HttpExchange(connection);
        } catch (IOException failure) {
            return null;
        }
    }

    private static void send(HttpURLConnection connection, byte[] body) throws IOException {
        connection.setDoOutput(true);
        connection.setFixedLengthStreamingMode(body.length);
        try (OutputStream request = connection.getOutputStream()) {
            request.write(body);
        }
    }

    int status() {
        return status;
    }

    String header(String name) {
        return connection.getHeaderField(name);
    }

    int read() {
        try {
            return reply == null ? -1 : reply.read(buffer);
        } catch (IOException failure) {
            return READ_FAILED;
        }
    }

    void close() {
        try {
            if (reply != null) reply.close();
        } catch (IOException failure) {
            connection.disconnect();
        }
    }
}
