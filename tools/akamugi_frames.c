/* tools/akamugi_frames.c — Akamugi v7 atlas dumper (Linux, plain C, no CoreGraphics).
 *
 * Includes the PR-head data header demo/app/MugiVector/MugiVectorData.h (byte-identical to
 * PR #1 head 3f5bed97f9d47d64d0745c8abbea0eeb9881d0e1) and replays what MGVPresent() does
 * in MugiVector.h: walk the clip's nodes parent-first, sample each joint track with the
 * same float32 linear interpolation as MGVSample(), compose the anchor-relative transform
 *   J(p) = key.pos + M(key) * (p - (ax, ay)),
 *   M(key) = [c*sx, s*sx, -s*sy, c*sy]   (c = cos(deg), s = sin(deg), y down),
 * and emit every brush path (move/line/cubic/close) with its points pushed through the
 * parent chain's world transform.  Opacity is the product of the joint opacities on the
 * parent chain.  The `single` shortcut in MGVPresent() is only a Core Animation
 * optimisation (it collapses a one-path joint into one CAShapeLayer); it is deliberately
 * NOT replicated here, so multi-brush children are never skipped.
 *
 * Usage:  akamugi_frames < jobs.txt  > frames.jsonl
 *   each input line:   <clip-name> <frame>
 *   each output line:  {"clip":"walk","frame":0,"shapes":[{"ops":[["M",x,y],...],"fill":N,
 *                       "stroke":N,"width":W,"opacity":O}, ...]}
 *   "width" is already scaled by sqrt(|det|) of the parent world linear part, because the
 *   Core Animation stroke lives in the shape layer and gets scaled by its ancestors.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "MugiVectorData.h"

typedef struct { double a, b, c, d, tx, ty; } Aff;

/* CGAffineTransformConcat(p, q): apply q first, then p. */
static Aff aff_mul(Aff p, Aff q) {
    Aff r;
    r.a = p.a * q.a + p.c * q.b;
    r.b = p.b * q.a + p.d * q.b;
    r.c = p.a * q.c + p.c * q.d;
    r.d = p.b * q.c + p.d * q.d;
    r.tx = p.a * q.tx + p.c * q.ty + p.tx;
    r.ty = p.b * q.tx + p.d * q.ty + p.ty;
    return r;
}

static const Aff kIdentity = { 1, 0, 0, 1, 0, 0 };

/* Verbatim copy of MugiVector.h MGVSample() (lines 73-90) so the sampling stays
 * bit-identical (float p and float key fields). */
static MGVKey mgv_sample(MGVTrack t, double frame) {
    const MGVKey *keys = MGVKeys + t.first;
    if (t.count < 2 || frame <= keys[0].frame) return keys[0];
    int low = 0, high = t.count - 1;
    if (frame >= keys[high].frame) return keys[high];
    while (high - low > 1) {
        int mid = (high + low) / 2;
        if (keys[mid].frame <= frame) low = mid;
        else high = mid;
    }
    MGVKey a = keys[low], b = keys[high];
    float p = (float)((frame - a.frame) / (b.frame - a.frame));
    a.x += p * (b.x - a.x); a.y += p * (b.y - a.y);
    a.degrees += p * (b.degrees - a.degrees);
    a.sx += p * (b.sx - a.sx); a.sy += p * (b.sy - a.sy);
    a.opacity += p * (b.opacity - a.opacity);
    return a;
}

/* MGVMatrix(key) + the anchor pin: layer local p maps to parent as
 * key.pos + M * (p - anchor).  M is the 2x2 linear part of CGAffineTransformMake(c*sx,
 * s*sx, -s*sy, c*sy, 0, 0). */
static Aff mgv_joint(MGVKey k, double ax, double ay) {
    double r = k.degrees * (3.14159265358979323846 / 180.0);
    double c = cos(r), s = sin(r);
    Aff m;
    m.a = c * k.sx; m.b = s * k.sx; m.c = -s * k.sy; m.d = c * k.sy;
    m.tx = k.x - (m.a * ax + m.c * ay);
    m.ty = k.y - (m.b * ax + m.d * ay);
    return m;
}

static int clip_named(const char *name) {
    if (name) {
        if (strncmp(name, "mugi_", 5) == 0) name += 5;
        for (int i = 0; i < MGVClipCount; i++)
            if (strcmp(name, MGVClips[i].name) == 0) return i;
    }
    return -1;
}

/* Transform a point and return it in 64 pt world space. */
static void put_num(FILE *out, double v) {
    /* avoid "-0.000" */
    if (v > -0.0005 && v < 0.0005) v = 0.0;
    fprintf(out, "%.3f", v);
}

static void emit_path(FILE *out, int clipIndex, double frame) {
    const MGVDescriptor spec = MGVClips[clipIndex];
    const MGVNode *nodes = MGVNodes + spec.firstNode;
    Aff world[MGVMaxNodes];      /* layer local -> world, for joints */
    double opacity[MGVMaxNodes]; /* accumulated joint opacity */
    int ok[MGVMaxNodes];
    int shapes = 0;

    fprintf(out, "{\"clip\":\"%s\",\"frame\":%.4f,\"shapes\":[", spec.name, frame);

    for (int i = 0; i < spec.nodeCount; i++) {
        const MGVNode n = nodes[i];
        Aff pw = kIdentity;
        double po = 1.0;
        int pok = 1;
        if (n.parent >= 0) {
            if (n.parent >= i) { pok = 0; } /* malformed; parent must precede child */
            else { pw = world[n.parent]; po = opacity[n.parent]; pok = ok[n.parent]; }
        }
        if (n.content >= 0) {
            /* brush node: points live in the parent chain's local frame */
            if (!pok || po <= 0.001) { ok[i] = 0; continue; }
            const MGVBrush brush = MGVBrushes[n.content];
            double det = pw.a * pw.d - pw.b * pw.c;
            double wscale = sqrt(fabs(det));
            double width = brush.width * wscale;
            if (brush.fill == 0 && (brush.stroke == 0 || width <= 0)) { ok[i] = 0; continue; }
            if (shapes) fputc(',', out);
            shapes++;
            fprintf(out, "{\"ops\":[");
            const float *v = MGVPaths + brush.first, *end = v + brush.count;
            int first = 1;
            while (v < end) {
                int op = (int)*v++;
                if (op == MGVMove || op == MGVLine) {
                    double x = v[0], y = v[1]; v += 2;
                    double wx = pw.a * x + pw.c * y + pw.tx;
                    double wy = pw.b * x + pw.d * y + pw.ty;
                    if (!first) fputc(',', out);
                    first = 0;
                    fprintf(out, "[\"%c\",", op == MGVMove ? 'M' : 'L');
                    put_num(out, wx); fputc(',', out); put_num(out, wy);
                    fputc(']', out);
                } else if (op == MGVCubic) {
                    double x[6];
                    for (int j = 0; j < 6; j++) x[j] = v[j];
                    v += 6;
                    if (!first) fputc(',', out);
                    first = 0;
                    fprintf(out, "[\"C\"");
                    for (int j = 0; j < 6; j += 2) {
                        double wx = pw.a * x[j] + pw.c * x[j + 1] + pw.tx;
                        double wy = pw.b * x[j] + pw.d * x[j + 1] + pw.ty;
                        fputc(',', out); put_num(out, wx); fputc(',', out); put_num(out, wy);
                    }
                    fputc(']', out);
                } else {
                    if (!first) fputc(',', out);
                    first = 0;
                    fprintf(out, "[\"Z\"]");
                }
            }
            fprintf(out, "],\"fill\":%u,\"stroke\":%u,\"width\":", brush.fill, brush.stroke);
            put_num(out, width);
            fprintf(out, ",\"opacity\":");
            if (po >= 0.999) fprintf(out, "1.000");
            else put_num(out, po);
            fputc('}', out);
            ok[i] = 1;
            world[i] = pw;
            opacity[i] = po;
        } else {
            /* joint node: content < 0 -> local track index -1 - content */
            if (!pok) { ok[i] = 0; continue; }
            int ti = (int)spec.firstTrack - 1 - (int)n.content;
            if (ti < 0 || ti >= (int)(sizeof(MGVTracks) / sizeof(MGVTracks[0]))) { ok[i] = 0; continue; }
            MGVTrack track = MGVTracks[ti];
            if (!track.count) { ok[i] = 0; continue; }   /* MGVPresent: continue on empty track */
            MGVKey key = mgv_sample(track, frame);
            Aff j = mgv_joint(key, n.ax, n.ay);
            world[i] = aff_mul(pw, j);
            opacity[i] = po * key.opacity;
            ok[i] = 1;
            if (opacity[i] <= 0.001) ok[i] = 1; /* still valid, children just fade out */
        }
    }
    fprintf(out, "]}");
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--clips") == 0) {
        printf("[");
        for (int i = 0; i < MGVClipCount; i++) {
            printf("%s{\"index\":%d,\"name\":\"%s\",\"frames\":%u,\"firstNode\":%u,"
                   "\"nodeCount\":%u,\"firstTrack\":%u}",
                   i ? "," : "", i, MGVClips[i].name, MGVClips[i].frames,
                   MGVClips[i].firstNode, MGVClips[i].nodeCount, MGVClips[i].firstTrack);
        }
        printf("]\n");
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--nodes") == 0) {
        /* debug helper: list nodes of one clip */
        if (argc < 3) return 2;
        int ci = clip_named(argv[2]);
        if (ci < 0) return 2;
        const MGVDescriptor spec = MGVClips[ci];
        for (int i = 0; i < spec.nodeCount; i++) {
            const MGVNode *n = MGVNodes + spec.firstNode + i;
            printf("%d parent=%d content=%d ax=%.3f ay=%.3f name=%s\n",
                   i, n->parent, n->content, n->ax, n->ay, n->name ? n->name : "-");
        }
        return 0;
    }

    char name[64];
    double frame;
    while (scanf("%63s %lf", name, &frame) == 2) {
        int ci = clip_named(name);
        if (ci < 0) {
            fprintf(stderr, "akamugi_frames: unknown clip '%s'\n", name);
            return 1;
        }
        emit_path(stdout, ci, frame);
        fputc('\n', stdout);
    }
    return 0;
}
