package com.cmcl.compat.mixin;

import com.cmcl.compat.DeferredResize;
import org.spongepowered.asm.mixin.Mixin;
import org.spongepowered.asm.mixin.Shadow;
import org.spongepowered.asm.mixin.Unique;
import org.spongepowered.asm.mixin.injection.At;
import org.spongepowered.asm.mixin.injection.Inject;
import org.spongepowered.asm.mixin.injection.callback.CallbackInfo;

/** Fabric 1.21.11 intermediary ABI; no shared state with the launcher class loader. */
@Mixin(targets = "net.minecraft.class_310", remap = false)
public abstract class MinecraftResizeMixin {
    @Unique private DeferredResize cmcl$resize;
    @Shadow public abstract void method_15993();

    @Unique private DeferredResize cmcl$resizeState() {
        // The first callback can run before mixin field initializers in the constructor.
        if (cmcl$resize == null) cmcl$resize = new DeferredResize();
        return cmcl$resize;
    }

    @Inject(method = "method_15993()V", at = @At("HEAD"), cancellable = true, require = 1)
    private void cmcl$beforeResize(CallbackInfo ci) {
        if (!cmcl$resizeState().begin()) ci.cancel();
    }

    @Inject(method = "method_15993()V", at = @At("RETURN"), require = 1)
    private void cmcl$afterResize(CallbackInfo ci) {
        cmcl$resizeState().completed();
        cmcl$drainResize();
    }

    @Inject(method = "<init>", at = @At("RETURN"), require = 1)
    private void cmcl$initialized(CallbackInfo ci) {
        cmcl$resizeState().initialized();
        cmcl$drainResize();
        System.out.println("[CMCL-RESIZE] schema=1 phase=client-initialized deferred="
            + cmcl$resize.deferredCount() + " applied=" + cmcl$resize.appliedCount());
    }

    @Unique private void cmcl$drainResize() {
        DeferredResize state = cmcl$resizeState();
        if (!state.beginDrain()) return;
        try {
            // Replay the client operation, not Window's already-consumed size callback.
            while (state.takePending()) method_15993();
        } finally {
            state.endDrain();
        }
    }

    @Inject(method = "close()V", at = @At("HEAD"), require = 1)
    private void cmcl$closed(CallbackInfo ci) {
        DeferredResize state = cmcl$resizeState();
        state.close();
        System.out.println("[CMCL-RESIZE] schema=1 phase=client-closed deferred="
            + state.deferredCount() + " applied=" + state.appliedCount());
    }
}
