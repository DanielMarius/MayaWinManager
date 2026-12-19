package org.danielmarius.maya;

public final class InterventionTest {
    private static void check(Intervention.Next actual, Intervention.Next expected) {
        if (actual != expected) throw new AssertionError(actual + " != " + expected);
    }
    public static void main(String[] args) {
        check(Intervention.next(7, 7, true), Intervention.Next.WAIT);
        check(Intervention.next(7, 7, false), Intervention.Next.SEND);
        check(Intervention.next(7, 8, false), Intervention.Next.CHANGED);
        check(Intervention.next(0, 0, false), Intervention.Next.CHANGED);
        System.out.println("Mobile intervention state checks passed.");
    }
}
