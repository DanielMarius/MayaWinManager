package org.danielmarius.maya;

final class Intervention {
    enum Next { WAIT, SEND, CHANGED }
    static Next next(long expected, long observed, boolean running) {
        if (expected <= 0 || observed != expected) return Next.CHANGED;
        return running ? Next.WAIT : Next.SEND;
    }
    private Intervention() {}
}
