package com.halo.decomp;

import android.annotation.TargetApi;
import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.os.Build;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Locale;

/**
 * How the app ended the last time, as the system recorded it (Android 11 and
 * later): whether it crashed, and for a crash in native code its tombstone's
 * signal, message and crashed thread's backtrace, which a crash in the
 * phone's own graphics driver leaves nowhere else that the app can read.
 */
final class LastExit {
    /** the most of a "not responding" trace kept: the main thread comes early in it */
    private static final int TRACE_KEPT = 64 * 1024;
    /** a tombstone larger than this is not read */
    private static final int TOMBSTONE_MAXIMUM = 8 * 1024 * 1024;
    private static final int FRAMES_KEPT = 64;

    private LastExit() {
    }

    /**
     * "crash TIME" or "closed TIME" (seconds since 1970), then, on lines of their own, what the system recorded;
     * null when it recorded nothing or cannot say.
     */
    static String describe(Context context) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R)
            return null;
        try {
            return describeRecorded(context);
        } catch (RuntimeException e) {
            return null;
        }
    }

    @TargetApi(Build.VERSION_CODES.R)
    private static String describeRecorded(Context context) {
        ActivityManager manager = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
        List<ApplicationExitInfo> exits = manager == null ? null :
            manager.getHistoricalProcessExitReasons(null, 0, 0);
        String process = context.getApplicationInfo().processName;

        if (exits == null)
            return null;
        // (the newest first; another process of the app's passed over)
        for (ApplicationExitInfo exit : exits) {
            if (process != null && !process.equals(exit.getProcessName()))
                continue;
            StringBuilder text = new StringBuilder();
            text.append(isCrash(exit) ? "crash " : "closed ").append(exit.getTimestamp() / 1000).append('\n');
            text.append(String.format(Locale.ROOT,
                "reason %s, status %d, importance %d, memory %d KB (rss %d KB), Android %s (API %d), %s %s\n",
                reasonName(exit.getReason()), exit.getStatus(), exit.getImportance(), exit.getPss(), exit.getRss(),
                Build.VERSION.RELEASE, Build.VERSION.SDK_INT, Build.MANUFACTURER, Build.MODEL));
            if (exit.getDescription() != null)
                text.append(exit.getDescription()).append('\n');
            if (isCrash(exit))
                appendTrace(text, exit);
            // (plain ASCII: the game's log, and JNI's own UTF-8 kept out of it)
            return text.toString().replaceAll("[^\\n\\t\\x20-\\x7e]", "?");
        }
        return null;
    }

    /** whether it ended against its player's will */
    @TargetApi(Build.VERSION_CODES.R)
    private static boolean isCrash(ApplicationExitInfo exit) {
        boolean used = exit.getImportance() <= ActivityManager.RunningAppProcessInfo.IMPORTANCE_FOREGROUND;

        switch (exit.getReason()) {
            case ApplicationExitInfo.REASON_CRASH:
            case ApplicationExitInfo.REASON_CRASH_NATIVE:
            case ApplicationExitInfo.REASON_ANR:
            case ApplicationExitInfo.REASON_INITIALIZATION_FAILURE:
                return true;
            case ApplicationExitInfo.REASON_EXIT_SELF:
                return exit.getStatus() != 0;
            // (out of memory while it was played; in the background, the system's everyday housekeeping)
            case ApplicationExitInfo.REASON_LOW_MEMORY:
            case ApplicationExitInfo.REASON_SIGNALED:
            case ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE:
                return used;
            default:
                return false;
        }
    }

    private static String reasonName(int reason) {
        String[] names = { "unknown", "exit", "signal", "low memory", "Java crash", "native crash", "not responding",
            "initialization failure", "permission change", "excessive resource usage", "closed by the user",
            "user stopped", "dependency died", "other", "freezer", "package state change", "package updated" };

        return reason >= 0 && reason < names.length ? names[reason] : Integer.toString(reason);
    }

    @TargetApi(Build.VERSION_CODES.R)
    private static void appendTrace(StringBuilder text, ApplicationExitInfo exit) {
        boolean tombstone = exit.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE;

        try (InputStream stream = exit.getTraceInputStream()) {
            if (stream == null)
                return;
            byte[] trace = read(stream, tombstone ? TOMBSTONE_MAXIMUM : TRACE_KEPT);
            if (tombstone)
                appendTombstone(text, trace);
            else
                text.append(new String(trace, StandardCharsets.UTF_8)).append('\n');
        } catch (IOException | RuntimeException e) {
            text.append("(its trace could not be read: ").append(e).append(")\n");
        }
    }

    private static byte[] read(InputStream stream, int maximum) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        byte[] buffer = new byte[16384];
        int count;

        while (bytes.size() < maximum
            && (count = stream.read(buffer, 0, Math.min(buffer.length, maximum - bytes.size()))) > 0)
            bytes.write(buffer, 0, count);
        return bytes.toByteArray();
    }

    /* ---------- a tombstone (system/core/debuggerd/proto/tombstone.proto), the fields wanted read by number */

    /** a message's fields, one after another */
    private static final class Message {
        private final byte[] bytes;
        private final int end;
        private int at;
        int field;
        long value;
        Message inner;

        Message(byte[] bytes, int start, int end) {
            this.bytes = bytes;
            this.at = start;
            this.end = end;
        }

        private long varint() {
            long result = 0;
            for (int shift = 0; shift < 64; shift += 7) {
                if (at >= end)
                    throw new IllegalArgumentException("cut short");
                byte next = bytes[at++];
                result |= (long) (next & 0x7f) << shift;
                if (next >= 0)
                    return result;
            }
            throw new IllegalArgumentException("not a number");
        }

        /** the next field: its number, and its value or (a string's, a message's) its bytes in inner */
        boolean next() {
            if (at >= end)
                return false;
            long key = varint();
            int size;

            field = (int) (key >>> 3);
            value = 0;
            inner = null;
            switch ((int) (key & 7)) {
                case 0:
                    value = varint();
                    return true;
                case 1:
                    size = 8;
                    break;
                case 2:
                    long length = varint();
                    if (length < 0 || length > end - at)
                        throw new IllegalArgumentException("cut short");
                    size = (int) length;
                    inner = new Message(bytes, at, at + size);
                    break;
                case 5:
                    size = 4;
                    break;
                default:
                    throw new IllegalArgumentException("not a tombstone");
            }
            if (size > end - at)
                throw new IllegalArgumentException("cut short");
            at += size;
            return true;
        }

        String text() {
            return new String(bytes, at, end - at, StandardCharsets.UTF_8);
        }

        Message again() {
            return new Message(bytes, at, end);
        }
    }

    private static void appendTombstone(StringBuilder text, byte[] bytes) {
        Message tombstone = new Message(bytes, 0, bytes.length);
        long crashed = 0;

        while (tombstone.next()) {
            if (tombstone.field == 6)
                crashed = tombstone.value;
            else if (tombstone.field == 10 && tombstone.inner != null)
                appendSignal(text, tombstone.inner);
            else if (tombstone.field == 14 && tombstone.inner != null)
                text.append("abort message: ").append(tombstone.inner.text()).append('\n');
        }
        tombstone = new Message(bytes, 0, bytes.length);
        while (tombstone.next()) {
            // (the threads: a map, each its number and the thread)
            if (tombstone.field != 16 || tombstone.inner == null)
                continue;
            long id = 0;
            Message thread = null;
            while (tombstone.inner.next()) {
                if (tombstone.inner.field == 1)
                    id = tombstone.inner.value;
                else if (tombstone.inner.field == 2)
                    thread = tombstone.inner.inner;
            }
            if (thread != null && id == crashed) {
                appendThread(text, id, thread);
                return;
            }
        }
    }

    private static void appendSignal(StringBuilder text, Message signal) {
        long number = 0, code = 0, address = 0;
        String name = "", codeName = "";
        boolean addressed = false;

        while (signal.next()) {
            switch (signal.field) {
                case 1: number = signal.value; break;
                case 2: name = signal.inner == null ? "" : signal.inner.text(); break;
                case 3: code = signal.value; break;
                case 4: codeName = signal.inner == null ? "" : signal.inner.text(); break;
                case 8: addressed = signal.value != 0; break;
                case 9: address = signal.value; break;
                default: break;
            }
        }
        text.append(String.format(Locale.ROOT, "signal %d (%s), code %d (%s)", number, name, (int) code, codeName));
        if (addressed)
            text.append(String.format(Locale.ROOT, ", address %016x", address));
        text.append('\n');
    }

    private static void appendThread(StringBuilder text, long id, Message thread) {
        Message names = thread.again();
        StringBuilder registers = new StringBuilder();
        String name = "";
        int frames = 0;

        while (names.next()) {
            if (names.field == 2 && names.inner != null) {
                name = names.inner.text();
            } else if (names.field == 3 && names.inner != null) {
                String register = "";
                long value = 0;
                while (names.inner.next()) {
                    if (names.inner.field == 1 && names.inner.inner != null)
                        register = names.inner.inner.text();
                    else if (names.inner.field == 2)
                        value = names.inner.value;
                }
                registers.append(String.format(Locale.ROOT, " %s %016x", register, value));
            }
        }
        text.append(String.format(Locale.ROOT, "thread %d (%s)\nregisters%s\nbacktrace:\n", id, name, registers));
        while (thread.next() && frames < FRAMES_KEPT) {
            if (thread.field != 4 || thread.inner == null)
                continue;
            long relative = 0, offset = 0;
            String function = "", file = "";
            while (thread.inner.next()) {
                Message frame = thread.inner;
                switch (frame.field) {
                    case 1: relative = frame.value; break;
                    case 4: function = frame.inner == null ? "" : frame.inner.text(); break;
                    case 5: offset = frame.value; break;
                    case 6: file = frame.inner == null ? "" : frame.inner.text(); break;
                    default: break;
                }
            }
            text.append(String.format(Locale.ROOT, "  #%02d pc %016x  %s", frames++, relative, file));
            if (!function.isEmpty())
                text.append(" (").append(function).append('+').append(offset).append(')');
            text.append('\n');
        }
    }
}
