// Copyright (c) 2026 The Whippet Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// pqcverify: independent check of a PQC Phase 1 carrier pair (TX_C + TX_R).
// Usage: pqcverify <txc_hex> <txr_hex>
#include "pqc/pqc_commitment.h"
#include "primitives/transaction.h"
#include "script/interpreter.h"
#include "script/standard.h"
#include "pubkey.h"
#include "core_io.h"
#include "hash.h"
#include "streams.h"
#include "utilstrencodings.h"
#include "version.h"
#include <cstdio>
#include <iostream>

static CTransaction Decode(const std::string& hex)
{
    std::vector<unsigned char> raw = ParseHex(hex);
    CDataStream ss(raw, SER_NETWORK, PROTOCOL_VERSION);
    CMutableTransaction mtx;
    ss >> mtx;
    return CTransaction(mtx);
}

int main(int argc, char** argv)
{
    if (argc != 3) { std::cerr << "usage: pqcverify <txc_hex> <txr_hex>\n"; return 2; }
    CTransaction txc = Decode(argv[1]);
    CTransaction txr = Decode(argv[2]);
    std::cout << "txc_id=" << txc.GetHash().GetHex() << "\n";
    std::cout << "txr_id=" << txr.GetHash().GetHex() << "\n";

    PQCCommitmentType type; uint256 commitment; uint32_t vout = 0;
    if (!PQCExtractCommitmentFromTx(txc, type, commitment, vout)) { std::cout << "no_commitment\n"; return 1; }
    std::cout << "commitment_type=" << PQCCommitmentTypeToString(type) << "\n";
    std::cout << "commitment_vout=" << vout << "\n";
    std::cout << "commitment_script=" << HexStr(txc.vout[vout].scriptPubKey) << "\n";

    bool spendsTxc = false;
    for (const auto& in : txr.vin) if (in.prevout.hash == txc.GetHash()) spendsTxc = true;
    std::cout << "txr_spends_txc=" << (spendsTxc ? "yes" : "no") << "\n";

    PQCCommitmentType ctype; std::vector<unsigned char> pk, sig;
    if (!PQCExtractKeyMaterialFromCarrier(txr, ctype, pk, sig)) { std::cout << "no_carrier_material\n"; return 1; }
    std::cout << "carrier_type=" << PQCCommitmentTypeToString(ctype) << " oqs=" << PQCGetOQSAlgorithmName(ctype) << "\n";
    std::cout << "pk_len=" << pk.size() << " sig_len=" << sig.size() << "\n";
    std::cout << "pk_hex=" << HexStr(pk) << "\n";
    std::cout << "sig_hex=" << HexStr(sig) << "\n";

    uint256 recomputed;
    PQCComputeCommitment(pk, sig, recomputed);
    // The OP_RETURN carries SHA256 in natural byte order; uint256 stores it the same way.
    bool commitOk = std::equal(recomputed.begin(), recomputed.end(), commitment.begin());
    std::cout << "sha256_pk_sig=" << HexStr(recomputed.begin(), recomputed.end()) << "\n";
    std::cout << "commitment_matches=" << (commitOk ? "yes" : "no") << "\n";

    CMutableTransaction base; CAmount carrierCost = 0;
    if (!PQCReconstructTxBase(txc, base, carrierCost)) { std::cout << "txbase_failed\n"; return 1; }
    std::cout << "carrier_cost=" << carrierCost << "\n";

    // TX_C input 0 is P2PKH: scriptSig = <ecdsa sig> <pubkey>. Rebuild its scriptPubKey.
    std::vector<std::vector<unsigned char>> stack;
    {
        CScript::const_iterator it = txc.vin[0].scriptSig.begin();
        opcodetype op; std::vector<unsigned char> data;
        while (txc.vin[0].scriptSig.GetOp(it, op, data)) stack.push_back(data);
    }
    CPubKey ecpub(stack.back());
    CScript spk0 = GetScriptForDestination(ecpub.GetID());
    std::cout << "input0_scriptpubkey=" << HexStr(spk0) << "\n";

    CTransaction baseConst(base);
    uint256 sighash = SignatureHash(spk0, baseConst, 0, SIGHASH_ALL, 0, SIGVERSION_BASE);
    std::cout << "txbase_hex=" << EncodeHexTx(baseConst) << "\n";
    std::cout << "sighash32=" << HexStr(sighash.begin(), sighash.end()) << "\n";

    bool sigOk = PQCVerify(ctype, pk, sighash.begin(), 32, sig);
    std::cout << "oqs_verify=" << (sigOk ? "PASSED" : "FAILED") << "\n";

    // Negative control: flip one byte of the message.
    uint256 bad = sighash; *bad.begin() ^= 1;
    std::cout << "oqs_verify_tampered_message=" << (PQCVerify(ctype, pk, bad.begin(), 32, sig) ? "PASSED" : "FAILED") << "\n";
    return (commitOk && sigOk) ? 0 : 1;
}
