package com.cmcl.launcher;

/** Safe fallback for standalone javac/tests. The HAP builder generates the product constant. */
public final class CmclBuildProfile {
    public static final boolean DEVELOPER_DIAGNOSTICS = false;
    private CmclBuildProfile() {}
}
