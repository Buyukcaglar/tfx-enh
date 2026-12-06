#include "profile.h"

#include <CommonCrypto/CommonDigest.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "files.h"
#include "pack.h"

static const struct known {
    const char *dos;
    long long size;
    const char *sha256;
    int required;
} KNOWN[] = {
    {"DID.DAT", 12681671, "4ec6b35627b12dfe41b9da59d09816fdf105aebb61d662c80553b8241c85b085", 1},
    {"TFX.DAT", 833674, "1df51f7dacb6d6598830820566aed840ef56445a7b4e76a80ecb0da318123aa5", 1},
    {"START.EXE", 36288, "c5a60c7791c971a872aaed1e19ef2638aab0b21eb1e039907b8d64eb8f8980d6", 1},
    {"CONFIG.EXE", 341897, "b97c4f32a7cf7183a8978fbb0717f95cbb71fe803cf34362150e8fa020006504", 0},
    {"GUS.COM", 23376, "dc8abddfd7deee6e25f3e625708684209a408420c74e3ae1c403e0d4d47a5925", 0},
    {"MISSIONS\\MISS830.MIS", 696, "98d26d4b42af77a6cb58c952a96b7f132c585c3ac484e98fd9d1142f20374173", 0},
    {"Q2.COM", 14750, "24d626ce3a436296cd4cbfeb4123c8eb0b26765cb73f6678346512fb064edbbf", 0},
    {"README.TXT", 2539, "2a77149174235c2bd3962d4224c7d674354b2e0d11441e0a4a035b34abd96c96", 0},
    {"TFX.ADV", 258, "6482c2a00ceec44eec11ad908421c22744278fdd23a2ba5aed825d5804849a16", 0},
    {"TFX.BAT", 15, "5354baa2500f72e3f75383ce671a096756db5432b9d198381d0b9d84bed5f545", 0},
    {"TFX.MK1", 924, "b20e0124d3810827f77bf0648cd0926e80b2d87473c893db435b3a91fc1bb139", 0},
    {"TFXMK1.TXT", 330, "c153c249c0361ca37d089e4e0c528c1ba5bc0e6882cdcc6277c3b96d670dad89", 0},
    {"TUNES\\INTRO.ADL", 8639, "17c3c16fe2e84d2d5c660e7c598a48cb0f6c1b4655f9034f7bd25b09d8d8d92f", 0},
    {"TUNES\\INTRO.RLD", 11217, "f8ce712588cb2e44b4f3c1241e32c274067a804774edd5e979543c03a1bedf17", 0},
    {"TUNES\\INTRO.SCC", 8515, "31da35289ebf7b04ece0bc94cbcd650c148d8edbb7fb5e1f2bcf72b1ae79564d", 0},
    {"UPDATE.DOC", 1828, "433927b002809ce28dd9ebe4c6af24762fa8911a04b04fefb10248a270d3f571", 0},
    {"WAYBIN\\COL", 2, "7eb70257593da06f682a3ddda54a9d260d4fc514f645237f5ca74b08f8da61a6", 0},
    {"WAYTXT\\COL", 2, "7eb70257593da06f682a3ddda54a9d260d4fc514f645237f5ca74b08f8da61a6", 0},
};

/* the later CD's installation, version 2.05 (src/host/profile.c: the
 * files of its DISK1.DAT and its DID.DAT; no UPDATE.DOC) */
static const struct known V205[] = {
    {"DID.DAT", 11509643, "e62a4b372a9a4b2d4c881a4ea6ec6b132e8db62f83d5f7e45ba05b772ffbee40", 1},
    {"TFX.DAT", 1032503, "2cc41a39fa95a2c9fd883c4220d7bdd9cca00c543c89b019eb270763f59d1d9a", 1},
    {"START.EXE", 36288, "c5a60c7791c971a872aaed1e19ef2638aab0b21eb1e039907b8d64eb8f8980d6", 1},
    {"CONFIG.EXE", 282334, "eaccf8f6d05f7a5dbf27e836cc10c6561c381334aa1339615e09b6c7fbff90be", 0},
    {"GUS.COM", 23376, "dc8abddfd7deee6e25f3e625708684209a408420c74e3ae1c403e0d4d47a5925", 0},
    {"MISSIONS\\MISS830.MIS", 696, "98d26d4b42af77a6cb58c952a96b7f132c585c3ac484e98fd9d1142f20374173", 0},
    {"Q2.COM", 14750, "24d626ce3a436296cd4cbfeb4123c8eb0b26765cb73f6678346512fb064edbbf", 0},
    {"README.TXT", 2539, "2a77149174235c2bd3962d4224c7d674354b2e0d11441e0a4a035b34abd96c96", 0},
    {"TFX.ADV", 258, "6482c2a00ceec44eec11ad908421c22744278fdd23a2ba5aed825d5804849a16", 0},
    {"TFX.BAT", 11, "b4772884d13924676f82fea2d80f5374f80c4b1aaa6c2e76dc68313dabdfdc68", 0},
    {"TFX.MK1", 924, "b20e0124d3810827f77bf0648cd0926e80b2d87473c893db435b3a91fc1bb139", 0},
    {"TFXMK1.TXT", 330, "c153c249c0361ca37d089e4e0c528c1ba5bc0e6882cdcc6277c3b96d670dad89", 0},
    {"TUNES\\INTRO.ADL", 8639, "17c3c16fe2e84d2d5c660e7c598a48cb0f6c1b4655f9034f7bd25b09d8d8d92f", 0},
    {"TUNES\\INTRO.RLD", 11217, "f8ce712588cb2e44b4f3c1241e32c274067a804774edd5e979543c03a1bedf17", 0},
    {"TUNES\\INTRO.SCC", 8515, "31da35289ebf7b04ece0bc94cbcd650c148d8edbb7fb5e1f2bcf72b1ae79564d", 0},
    {"WAYBIN\\COL", 2, "7eb70257593da06f682a3ddda54a9d260d4fc514f645237f5ca74b08f8da61a6", 0},
    {"WAYTXT\\COL", 2, "7eb70257593da06f682a3ddda54a9d260d4fc514f645237f5ca74b08f8da61a6", 0},
};

static const struct release {
    const struct known *files;
    size_t n;
    const char *name, *script;
} RELEASES[2] = {
    {KNOWN, sizeof KNOWN / sizeof KNOWN[0], "TFX, Ocean CD edition (1995)", "cd_demo"},
    {V205, sizeof V205 / sizeof V205[0], "TFX version 2.05, the later CD (1994)", "tfx"},
};

const char *tfx_mac_release_script(int release) { return RELEASES[release == 1].script; }

int tfx_mac_sha256_file(const char *path, char hex[65]) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    CC_SHA256_CTX c;
    CC_SHA256_Init(&c);
    static unsigned char buf[1 << 16];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        CC_SHA256_Update(&c, buf, (CC_LONG)n);
    int ok = !ferror(f);
    fclose(f);
    unsigned char d[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256_Final(d, &c);
    for (int i = 0; i < CC_SHA256_DIGEST_LENGTH; i++)
        snprintf(hex + 2 * i, 3, "%02x", d[i]);
    return ok;
}

void tfx_mac_sha256_bytes(const void *data, size_t n, char hex[65]) {
    CC_SHA256_CTX c;
    CC_SHA256_Init(&c);
    for (size_t at = 0; at < n;) {
        size_t k = n - at > (1u << 30) ? (1u << 30) : n - at;
        CC_SHA256_Update(&c, (const unsigned char *)data + at, (CC_LONG)k);
        at += k;
    }
    unsigned char d[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256_Final(d, &c);
    for (int i = 0; i < CC_SHA256_DIGEST_LENGTH; i++)
        snprintf(hex + 2 * i, 3, "%02x", d[i]);
}

static void fail(tfx_mac_profile *p, tfx_mac_profile_status s, const char *text) {
    if (p->status == TFX_MAC_BASELINE || s < p->status) {
        p->status = s;
        snprintf(p->message, sizeof p->message, "%s", text);
    }
}

/* a known file's state: 0 absent, 1 present (*size, hex: its digest, or
 * "" when it cannot be read) */
typedef int (*probe_fn)(void *ctx, const char *dos, long long *size, char hex[65]);

static int check(probe_fn probe, void *ctx, tfx_mac_profile *p) {
    char text[1024];
    /* the release: the one whose TFX.DAT the folder's is (2.01's list when neither) */
    long long tsize = 0;
    char thex[65] = "";
    if (probe(ctx, "TFX.DAT", &tsize, thex) && tsize == V205[1].size && !strcmp(thex, V205[1].sha256))
        p->release = 1;
    const struct release *rel = &RELEASES[p->release];
    for (size_t i = 0; i < rel->n; i++) {
        const struct known *k = &rel->files[i];
        long long size = 0;
        char hex[65] = "";
        if (!probe(ctx, k->dos, &size, hex)) {
            p->absent++;
            if (k->required && !strcmp(k->dos, "DID.DAT"))
                fail(p, TFX_MAC_NOT_GAME,
                     "This folder is not a TFX installation: DID.DAT is missing. Choose the folder TFX was installed "
                     "to, the one holding DID.DAT, TFX.DAT and START.EXE.");
            else if (k->required) {
                snprintf(text, sizeof text,
                         "The TFX installation is incomplete: %s is missing. Install the game again from the CD and "
                         "choose its folder.", k->dos);
                fail(p, TFX_MAC_INCOMPLETE, text);
            }
            continue;
        }
        if (size == k->size && !hex[0]) {
            p->differ++;
            if (k->required) {
                snprintf(text, sizeof text, "%s cannot be read (check the folder's permissions).", k->dos);
                fail(p, TFX_MAC_UNREADABLE, text);
            }
            continue;
        }
        if (size != k->size || strcmp(hex, k->sha256)) {
            p->differ++;
            if (k->required) {
                snprintf(text, sizeof text,
                         "%s differs from the supported release (%s: %lld bytes, SHA-256 %.16s...; this file has "
                         "%lld bytes). Other editions and modified files are not supported.",
                         k->dos, rel->name, k->size, k->sha256, size);
                fail(p, TFX_MAC_UNSUPPORTED, text);
            }
            continue;
        }
        p->matched++;
    }
    if (p->status == TFX_MAC_BASELINE)
        snprintf(p->edition, sizeof p->edition, "%s", rel->name);
    return p->status == TFX_MAC_BASELINE;
}

static int probe_folder(void *ctx, const char *dos, long long *size, char hex[65]) {
    char path[TFX_MAC_PATH];
    struct stat st;
    if (!tfx_mac_resolve(ctx, dos, path, sizeof path, 0) || stat(path, &st) || !S_ISREG(st.st_mode))
        return 0;
    *size = (long long)st.st_size;
    if (!tfx_mac_sha256_file(path, hex))
        hex[0] = 0;
    return 1;
}

int tfx_mac_profile_check(const char *root, tfx_mac_profile *p) {
    memset(p, 0, sizeof *p);
    struct stat st;
    if (stat(root, &st) || !S_ISDIR(st.st_mode)) {
        fail(p, TFX_MAC_NOT_FOLDER, "The selected item is not a folder that can be read.");
        return 0;
    }
    return check(probe_folder, (void *)root, p);
}

static int probe_pack(void *ctx, const char *dos, long long *size, char hex[65]) {
    const tfx_mac_pack *pk = ctx;
    int i = tfx_mac_pack_find(pk, dos);
    if (i < 0)
        return 0;
    *size = pk->size[i];
    tfx_mac_sha256_bytes(pk->data[i], pk->size[i], hex);
    return 1;
}

int tfx_mac_profile_check_pack(const tfx_mac_pack *pack, tfx_mac_profile *p) {
    memset(p, 0, sizeof *p);
    return check(probe_pack, (void *)pack, p);
}
