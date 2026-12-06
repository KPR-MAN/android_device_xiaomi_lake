// HIDL IGatekeeper@1.0 passthrough impl that forwards to the AIDL gatekeeper HAL.
#include <android/hardware/gatekeeper/1.0/IGatekeeper.h>

#include <android/binder_ibinder.h>
extern "C" AIBinder* AServiceManager_getService(const char* instance);
#include <android/binder_parcel.h>
#include <android/binder_status.h>
#include <unistd.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <endian.h>
#include <vector>
#include <mutex>
#include <stdlib.h>

using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::Void;
using namespace ::android::hardware::gatekeeper::V1_0;

static void glog(const char* fmt, ...) {
    FILE* f = fopen("/tmp/gkproxy.log", "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f); fclose(f);
}

static const char* kName = "android.hardware.gatekeeper.IGatekeeper/default";
enum { TX_DELETE_ALL = 1, TX_DELETE_USER = 2, TX_ENROLL = 3, TX_VERIFY = 4 };

static void* cbCreate(void*) { return nullptr; }
static void cbDestroy(void*) {}
static binder_status_t cbTransact(AIBinder*, transaction_code_t, const AParcel*, AParcel*) { return STATUS_UNKNOWN_TRANSACTION; }

static AIBinder* getBinder() {
    static std::mutex m; static AIBinder* b = nullptr;
    std::lock_guard<std::mutex> l(m);
    if (b) return b;
    for (int i = 0; i < 40 && !b; i++) {
        b = AServiceManager_getService(kName);
        if (!b) usleep(250000);
    }
    glog("getBinder -> %p", b);
    if (b) {
        static AIBinder_Class* clazz = AIBinder_Class_define("android.hardware.gatekeeper.IGatekeeper", cbCreate, cbDestroy, cbTransact);
        bool ok = AIBinder_associateClass(b, clazz);
        glog("associateClass -> %d", (int)ok);
    }
    return b;
}

static bool allocBytes(void* arrayData, int32_t length, int8_t** outBuffer) {
    auto* v = static_cast<std::vector<uint8_t>*>(arrayData);
    if (length < 0) return false;
    v->resize(length);
    *outBuffer = reinterpret_cast<int8_t*>(v->data());
    return true;
}

struct Resp { int32_t code = -1; uint32_t timeout = 0; std::vector<uint8_t> data; };

// Runs one transaction. `fill` writes args. Returns parcel (caller deletes) or null.
template <typename F>
static AParcel* txn(int code, F fill) {
    AIBinder* b = getBinder();
    if (!b) return nullptr;
    AParcel* in = nullptr;
    binder_status_t ps = AIBinder_prepareTransaction(b, &in);
    if (ps != STATUS_OK) { glog("prepareTransaction failed %d", ps); return nullptr; }
    fill(in);
    AParcel* out = nullptr;
    binder_status_t st = AIBinder_transact(b, code, &in, &out, 0);
    if (st != STATUS_OK) { glog("transact %d failed %d", code, st); return nullptr; }
    AStatus* s = nullptr;
    st = AParcel_readStatusHeader(out, &s);
    bool ok = st == STATUS_OK && s && AStatus_isOk(s);
    if (!ok) glog("status header bad st=%d exc=%d", st, s ? AStatus_getExceptionCode(s) : -1);
    if (s) AStatus_delete(s);
    if (!ok) { AParcel_delete(out); return nullptr; }
    return out;
}

static void bytes(AParcel* p, const hidl_vec<uint8_t>& v) {
    AParcel_writeByteArray(p, reinterpret_cast<const int8_t*>(v.data()), v.size());
}

#pragma pack(push, 1)
struct hw_auth_token_t {
    uint8_t version; uint64_t challenge; uint64_t user_id; uint64_t authenticator_id;
    uint32_t authenticator_type; uint64_t timestamp; uint8_t hmac[32];
};
#pragma pack(pop)

struct GkProxy : public IGatekeeper {
    Return<void> enroll(uint32_t uid, const hidl_vec<uint8_t>& curH, const hidl_vec<uint8_t>& cur,
                        const hidl_vec<uint8_t>& des, enroll_cb cb) override {
        GatekeeperResponse r; r.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE; r.timeout = 0;
        AParcel* out = txn(TX_ENROLL, [&](AParcel* in) {
            AParcel_writeInt32(in, (int32_t)uid); bytes(in, curH); bytes(in, cur); bytes(in, des); });
        if (out) {
            int32_t nonnull = 0, size = 0, code = 0, tmo = 0; int64_t sid = 0;
            int32_t start = AParcel_getDataPosition(out);
            AParcel_readInt32(out, &nonnull); AParcel_readInt32(out, &size);
            AParcel_readInt32(out, &code); AParcel_readInt32(out, &tmo); AParcel_readInt64(out, &sid);
            std::vector<uint8_t> data;
            binder_status_t st = AParcel_readByteArray(out, &data, allocBytes);
            glog("enroll code=%d tmo=%d size=%d data=%zu st=%d", code, tmo, size, data.size(), st);
            (void)start;
            r.code = (GatekeeperStatusCode)code; r.timeout = tmo;
            r.data.resize(data.size()); if (!data.empty()) memcpy(r.data.data(), data.data(), data.size());
            AParcel_delete(out);
        }
        cb(r); return Void();
    }
    Return<void> verify(uint32_t uid, uint64_t challenge, const hidl_vec<uint8_t>& h,
                        const hidl_vec<uint8_t>& pw, verify_cb cb) override {
        GatekeeperResponse r; r.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE; r.timeout = 0;
        AParcel* out = txn(TX_VERIFY, [&](AParcel* in) {
            AParcel_writeInt32(in, (int32_t)uid); AParcel_writeInt64(in, (int64_t)challenge);
            bytes(in, h); bytes(in, pw); });
        if (out) {
            int32_t nonnull = 0, size = 0, code = 0, tmo = 0;
            AParcel_readInt32(out, &nonnull); AParcel_readInt32(out, &size);
            AParcel_readInt32(out, &code); AParcel_readInt32(out, &tmo);
            r.code = (GatekeeperStatusCode)code; r.timeout = tmo;
            glog("verify code=%d tmo=%d size=%d", code, tmo, size);
            if (code == 0 || code == 1) {
                int32_t nn2 = 0, sz2 = 0, atype = 0, nn3 = 0, sz3 = 0;
                int64_t chal = 0, uidv = 0, aid = 0, ts = 0;
                AParcel_readInt32(out, &nn2); AParcel_readInt32(out, &sz2);
                AParcel_readInt64(out, &chal); AParcel_readInt64(out, &uidv); AParcel_readInt64(out, &aid);
                AParcel_readInt32(out, &atype);
                AParcel_readInt32(out, &nn3); AParcel_readInt32(out, &sz3); AParcel_readInt64(out, &ts);
                std::vector<uint8_t> mac;
                binder_status_t st = AParcel_readByteArray(out, &mac, allocBytes);
                glog("verify token nn=%d sz=%d chal=%lld uid=%lld aid=%lld atype=%d ts=%lld mac=%zu st=%d",
                     nn2, sz2, (long long)chal, (long long)uidv, (long long)aid, atype, (long long)ts, mac.size(), st);
                hw_auth_token_t t; memset(&t, 0, sizeof(t));
                t.version = 0; t.challenge = chal; t.user_id = uidv; t.authenticator_id = aid;
                t.authenticator_type = htobe32((uint32_t)atype); t.timestamp = htobe64((uint64_t)ts);
                memcpy(t.hmac, mac.data(), mac.size() < 32 ? mac.size() : 32);
                r.data.resize(sizeof(t)); memcpy(r.data.data(), &t, sizeof(t));
            }
            AParcel_delete(out);
        }
        cb(r); return Void();
    }
    Return<void> deleteUser(uint32_t uid, deleteUser_cb cb) override {
        GatekeeperResponse r; r.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE; r.timeout = 0;
        AParcel* out = txn(TX_DELETE_USER, [&](AParcel* in) { AParcel_writeInt32(in, (int32_t)uid); });
        if (out) { r.code = GatekeeperStatusCode::STATUS_OK; AParcel_delete(out); }
        cb(r); return Void();
    }
    Return<void> deleteAllUsers(deleteAllUsers_cb cb) override {
        GatekeeperResponse r; r.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE; r.timeout = 0;
        AParcel* out = txn(TX_DELETE_ALL, [&](AParcel*) {});
        if (out) { r.code = GatekeeperStatusCode::STATUS_OK; AParcel_delete(out); }
        cb(r); return Void();
    }
};

extern "C" IGatekeeper* HIDL_FETCH_IGatekeeper(const char* /*name*/) {
    glog("HIDL_FETCH_IGatekeeper called");
    return new GkProxy();
}

namespace std { inline namespace __1 {
__attribute__((noreturn, weak)) void __libcpp_verbose_abort(const char* fmt, ...) { abort(); }
}}
