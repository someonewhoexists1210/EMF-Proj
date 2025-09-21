#!/usr/bin/env python3
import io
import argparse, struct, csv, os, sys

HEADER = struct.Struct("<QHBxxxxx")  # time_us (uint64), samples (uint16), adc (uint8), 5 pad bytes = 16 bytes total
SAMPLE_BYTES = 2  # uint16_t per sample, little-endian

def positive_float(x: str) -> float:
    try:
        v = float(x)
    except ValueError:
        raise argparse.ArgumentTypeError("must be a float")
    if v <= 0:
        raise argparse.ArgumentTypeError("must be > 0")
    return v

def parse_args():
    p = argparse.ArgumentParser(description="Parse ESP32 data.bin (mixed HF/LF chunks) into CSV(s).")
    p.add_argument("binfile", help="Path to data.bin")
    p.add_argument("--outdir", default=".", help="Output directory (default: current dir)")
    p.add_argument("--hf-rate", type=positive_float, default=350000.0, help="HF sampling rate in samples/sec (default: 350000)")
    p.add_argument("--lf-rate", type=positive_float, default=25000.0,  help="LF sampling rate in samples/sec (default: 25000)")
    p.add_argument("--hf-step", type=int, default=1, help="Keep every Nth HF sample (default: 1 = keep all)")
    p.add_argument("--lf-step", type=int, default=1, help="Keep every Nth LF sample (default: 1 = keep all)")
    p.add_argument("--single-csv", action="store_true", help="Write a single mixed CSV instead of split hf.csv / lf.csv")
    return p.parse_args()

def ensure_out(path):
    os.makedirs(path, exist_ok=True)

def open_csvs(outdir, single_csv):
    if single_csv:
        f = open(os.path.join(outdir, "data.csv"), "w", newline="")
        w = csv.writer(f)
        w.writerow(["t_us","adc","value"])
        return {"mix": (f,w)}
    else:
        fhf = open(os.path.join(outdir, "hf.csv"), "w", newline="")
        whf = csv.writer(fhf); whf.writerow(["t_us","value"])
        flf = open(os.path.join(outdir, "lf.csv"), "w", newline="")
        wlf = csv.writer(flf); wlf.writerow(["t_us","value"])
        return {"hf": (fhf,whf), "lf": (flf,wlf)}

def close_all(handles):
    for _, (f,_) in handles.items():
        f.flush(); f.close()

def iter_chunks(f: io.BufferedReader):
    while True:
        hdr = f.read(HEADER.size)
        if not hdr:
            return
        if len(hdr) != HEADER.size:
            sys.stderr.write("WARN: trailing bytes not forming a full header; stopping.\n")
            return
        time_us, samples, adc = HEADER.unpack(hdr)
        payload = f.read(samples * SAMPLE_BYTES)
        if len(payload) != samples * SAMPLE_BYTES:
            sys.stderr.write("WARN: truncated payload; stopping.\n")
            return
        yield time_us, samples, adc, payload

def main():
    args = parse_args()
    ensure_out(args.outdir)
    handles = open_csvs(args.outdir, args.single_csv)

    dt_hf = 1e6 / args.hf_rate
    dt_lf = 1e6 / args.lf_rate

    total_chunks = 0
    total_rows = {"hf": 0, "lf": 0, "mix": 0}

    with open(args.binfile, "rb") as f:
        for t0, n, adc, payload in iter_chunks(f):
            total_chunks += 1
            if adc == 1:
                dt = dt_hf
                decim = args.hf_decim
                tag = "hf"
            elif adc == 0:
                dt = dt_lf
                decim = args.lf_decim
                tag = "lf"
            else:
                sys.stderr.write(f"WARN: unknown adc={adc} at chunk #{total_chunks}; skipping.\n")
                continue

            # Interpret payload as little-endian unsigned shorts
            samples = struct.unpack("<" + "H" * n, payload)

            key = "mix" if args.single_csv else tag
            f_out, w_out = handles[key]

            for i, val in enumerate(samples):
                if decim > 1 and (i % decim) != 0: 
                    continue
                t_us = int(round(t0 + i * dt)) if dt is not None else t0
                w_out.writerow([t_us, adc, int(val)])
                total_rows[key] += 1
            

    close_all(handles)
    if args.single_csv:
        print(f"Done. Chunks: {total_chunks}. Rows written: mix={total_rows['mix']}.")
    else:
        print(f"Done. Chunks: {total_chunks}. Rows written: hf={total_rows['hf']}, lf={total_rows['lf']}.")

if __name__ == "__main__":
    main()
