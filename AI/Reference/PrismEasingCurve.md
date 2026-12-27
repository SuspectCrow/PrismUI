# PrismEasingCurve

An easing curve for interaction animations.

## Settings

- `Type: EPrismEasing(Linear|EaseIn|EaseOut|EaseInOut|EaseOutCubic|EaseInOutCubic|EaseOutBack|CubicBezier) = EaseOutCubic`
- `Bezier: Vector4 {if Type == EPrismEasing::CubicBezier}`: Control points x1, y1, x2, y2, as in CSS cubic-bezier().
