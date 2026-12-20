#!/usr/bin/env python3
"""Extract selected self-contained device kernels and replace their host launches."""
import argparse
import json
import re
from pathlib import Path

MODULES = {
    "r9": ("compiler/middleend/adapters_r9/r9_allocate.cu", (
        "r9_compact_marks", "r9_compact_finish", "r9_compact_inverse",
        "r9_compact_i64", "r9_compact_u8", "r9_compact_bits",
        "r9_compact_phi", "r9_compact_home", "r9_bounds",
        "r9_base_order", "r9_base_filter_values", "r9_base_filter_apply", "r9_commit",
        "r9_mark_phi", "r9_compact_hulls", "r9_exclude", "r9_base_prepare",
        "r9_base_choose", "r9_safe", "r9_prepare", "r9_gather", "r9_run_block")),
    "r20": ("compiler/middleend/r20_live/stage.cu", (
        "r20_fixed_finish", "r7_r13_unmap", "r7_region_free", "choose_next",
        "r7_region_flags", "r7_region_choose", "r7_r13_flags", "r7_r13_scatter", "r20_region_mask",
        "collect_calls", "capacity_gate", "stage_write", "stage_commit", "ncc_unified_ssa_cfg_literal", "ncc_unified_ssa_r13_flags", "r20_region_flags", "r20_region_diff", "r20_fixed_check")),
    "model": ("compiler/middleend/r20_live/model.cuh", ("biasrelu", "locator_decision", "selector_decision")),
    "branch": ("compiler/optimizer/g4b15_branch/branch.cu", (
        "g15_keep", "g15_pack", "g15_commit", "g15b_imm_drop", "g15b_imm_keep", "g15b_imm_pack", "g15_refs")),
    "address": ("compiler/optimizer/address_weights/g4b16c_core.cu", ("ncc_g4b16c_keep_kernel",)),
}

HELPERS = {
    "compiler/middleend/r20_live/recovery7_pack.h": (
        "r7_region_flag", "r7_free_flag", "r7_region_choose_lane", "r7_r13_flag", "r7_r13_pack_lane"),
    "compiler/middleend/r20_live/region_core.h": ("r20_region_blocked",),
    "compiler/optimizer/g4b15_branch/branch_core.h": ("g15_edit_row",),
}

AGGREGATES = {
    "E2SSA": {**dict.fromkeys(("B","C","E","K","F","G","P","O"), "long long"),
              **dict.fromkeys(("counts","rows","args","targets","mem","call","order","edges","blocks","phi"), "const long long*"),
              "live":"const unsigned char*", "producer":"const unsigned*"},
    "RegionalCandidates": {"C":"int", "op":"int*", "width":"int*", "value":"long long*",
        "ref":"int*", "count":"int*", **dict.fromkeys(("ids","leaf","reason","meta","keep","prefix"), "long long*")},
    "E2Result": {**dict.fromkeys(("B","C","O","V","K","F","P","R","W","Gphys","H"), "long long"),
        **dict.fromkeys(("headers","operands","abi","count","block_offsets","row_order","row_offsets",
                          "home","begin","end","owner","bank","width","record","frame","saved","moves",
                          "phys_headers","phys_operands","phys_count","phys_blocks","phys_functions","edge_routes"), "long long*"),
        "mir_status":"unsigned*", "ra_status":"unsigned*", "valid":"unsigned char*"},
}

def aggregate_helpers(root):
    source = (root / "compiler/middleend/r20_live/region_core.h").read_text(encoding="utf-8-sig")
    helpers, calls = [], {}
    for name in ("r20_region_difference", "r20_fixed_binding"):
        m = re.search(r"static\s+R20_R_HD\s+(?:E2I|bool)\s+" + name + r"\s*\((.*?)\)\s*\{", source, re.S)
        if not m:
            raise ValueError("Missing aggregate helper " + name)
        brace = source.index("{", m.start())
        tail = source[brace:end_brace(source, brace)]
        params, expansion = [], []
        for raw in m[1].split(","):
            raw = raw.strip()
            agg = re.fullmatch(r"const\s+(E2SSA|E2Result)\s*&\s*(\w+)", raw)
            if agg:
                typ, var = agg.groups()
                fields = list(dict.fromkeys(re.findall(r"\b" + var + r"\.(\w+)", tail)))
                for field in fields:
                    params.append(AGGREGATES[typ][field] + " " + var + "_" + field)
                    expansion.append((var, var + "." + field))
                    tail = re.sub(r"\b" + var + r"\." + field + r"\b", var + "_" + field, tail)
            else:
                params.append(device_types(raw))
                expansion.append((re.search(r"(\w+)$", raw)[1], None))
        ret = "int" if name == "r20_fixed_binding" else "long long"
        helpers.append(ret + " ncc_dev_" + name + "(" + ",".join(params) + ")" + device_types(tail))
        calls[name] = expansion
    return helpers, calls

def expand_helper_calls(body, calls):
    for name, fields in calls.items():
        # The aggregate arguments in these calls are simple identifiers.
        pat = (r"\b" + name + r"\(([^,]+),\s*(\w+)" +
               (r",\s*(\w+)" if name == "r20_region_difference" else ""))
        def replace(m):
            variables = {"s":m[2]}
            if name == "r20_region_difference":
                variables["m"] = m[3]
            values = [m[1]]
            for var, field in fields:
                if field and var in variables:
                    values.append(variables[var] + field[len(var):])
            return "ncc_dev_" + name + "(" + ",".join(values)
        # fixed_binding has no leading index argument.
        if name == "r20_fixed_binding":
            body = re.sub(r"\br20_fixed_binding\((\w+),", lambda m:
                "ncc_dev_r20_fixed_binding(" + ",".join(m[1] + field[len(var):]
                    for var, field in fields if field) + ",", body)
        else:
            body = re.sub(pat + r",", lambda m: replace(m) + ",", body)
    return body

def lower_aggregates(body):
    """Pass only referenced by-value fields to PTX, retaining the host ABI."""
    signature = re.match(r"(__global__ void \w+\()(.*?)(\)\s*\{)", body, re.S)
    if not signature:
        raise ValueError("Invalid kernel signature")
    params = [p.strip() for p in signature[2].split(",")]
    native, host, addresses, templates = [], [], [], []
    tail = body[signature.end():]
    # Inline this reference-only helper before determining field use.
    tail = re.sub(r"r20_region_flag\(q,(\w+)\)",
                  r"(\1.reason[q]==1 && \1.meta[q*7+6]==0 && \1.meta[q*7+3]>0 && \1.meta[q*7+3]==\1.meta[q*7+5])", tail)
    for param in params:
        m = re.fullmatch(r"(E2SSA|E2Result|RegionalCandidates)\s+(\w+)", param)
        if m:
            typ, var = m.groups()
            fields = list(dict.fromkeys(re.findall(r"\b" + var + r"\.(\w+)", tail)))
            if not fields or any(f not in AGGREGATES[typ] for f in fields):
                raise ValueError("Unsupported aggregate access " + param)
            template = "NccAggregate" + var
            templates.append(template)
            host.append(template + " " + var)
            for field in fields:
                name = var + "_" + field
                native.append(AGGREGATES[typ][field] + " " + name)
                addresses.append("&" + var + "." + field)
                tail = re.sub(r"\b" + var + r"\." + field + r"\b", name, tail)
        elif re.fullmatch(r"(?:const\s+)?R20IPlan\s*\*\s*\w+", param):
            var = re.search(r"(\w+)$", param)[1]
            tail = lower_plan_fields(tail, var)
            const = "const " if param.startswith("const") else ""
            native.append(const + "long long* " + var)
            host.append(const + "void* " + var)
            addresses.append("&" + var)
        else:
            native.append(param)
            host.append(param)
            addresses.append(None)
    return signature[1] + ", ".join(native) + signature[3] + tail, host, addresses, templates

def lower_plan_fields(body, var):
    # R20IPlan is five scalar words, 17 source IDs and 17 pairs of IDs.
    body = re.sub(r"\b" + var + r"->a\[([^\]]+)\]\[([^\]]+)\]",
                  lambda m: f"{var}[22+2*({m[1]})+({m[2]})]", body)
    body = re.sub(r"\b" + var + r"->src\[([^\]]+)\]",
                  lambda m: f"{var}[5+({m[1]})]", body)
    for field, index in {"call":0,"pos":1,"n":2,"ret":3,"incoming_mem":4}.items():
        body = body.replace(var + "->" + field, f"{var}[{index}]")
    return body

def inline_stage_helpers(body, name, root):
    if name not in ("capacity_gate", "stage_write"):
        return body
    if name == "capacity_gate":
        body = body.replace("!r20_stable_capacity(s,p,active,rep)",
            "!(p->call>=0 && s.counts[0]>=1 && s.counts[0]<=s.C && s.counts[3]>=0 && s.counts[3]<=s.E && p->call<s.counts[0] && active[p->call] && rep[p->call]==p->call && p->n>=0 && p->n<=16 && p->n<=s.C-s.counts[0] && p->n<=s.E-s.counts[3])")
        return body
    source = (root / "compiler/middleend/r20_live/kernels.h").read_text(encoding="utf-8-sig")
    m = re.search(r"R20_FN void r20_write\([^;]*?\)\s*\{", source)
    if not m:
        raise ValueError("Missing R20 write helper")
    brace = source.index("{", m.start())
    write = source[brace+1:end_brace(source, brace)-1]
    write = write.replace("const R20IPlan *p=plans+b;", "const long long *p=plans+56*b;")
    write = lower_plan_fields(write, "p")
    write = write.replace("r20_ref(ph[0],n)", "(ph[0]>=0&&ph[0]<n)")
    write = device_types(write)
    replacement = "{long long b=0;const long long *plans=p;" + write + "}"
    replacement += "{if(i>=s.counts[0]&&i<s.counts[0]+p[2]){active[i]=1;rep[i]=i;}}"
    return body.replace("r20_write(s,d,p,0,i);r20_stable_meta(s,p,active,rep,i);", replacement)

def device_types(body):
    body = re.sub(r"\b(?:E2I|GI|I)\b", "long long", body)
    body = re.sub(r"\bB\b", "unsigned char", body)
    body = re.sub(r"\bbool\b", "int", body)
    return re.sub(r"\b(?:true|false)\b", lambda m: "1" if m[0] == "true" else "0", body)

def rename_helpers(body):
    for names in HELPERS.values():
        for name in names:
            body = re.sub(r"\b" + name + r"\b", "ncc_dev_" + name, body)
    return body

def extract_helpers(root):
    result = []
    for path, names in HELPERS.items():
        source = (root / path).read_text(encoding="utf-8-sig")
        for name in names:
            m = re.search(r"(?:static\s+(?:R7_HD|R20_R_HD)|G15_FN)\s+(?:E2I|int|bool|void)\s+" + name + r"\s*\(", source)
            if not m:
                raise ValueError("Missing device helper " + name)
            brace = source.index("{", m.end())
            body = source[m.start():end_brace(source, brace)]
            body = re.sub(r"^(?:static\s+(?:R7_HD|R20_R_HD)|G15_FN)", "__device__", body)
            result.append(rename_helpers(device_types(body)))
    return result


def allocator_cooperative(root):
    """Lower the four-word R9 scratch record without changing its storage."""
    source = (root / "compiler/middleend/adapters_r9/r9_allocate.cu").read_text(encoding="utf-8-sig")
    helpers = []
    for name in ("r9_scan", "r9_block"):
        m = re.search(r"__device__\s+static\s+[^;{}\n]+?\b" + name + r"\s*\(", source)
        if not m:
            raise ValueError("Missing cooperative helper " + name)
        brace = source.index("{", m.end())
        body = source[m.start():end_brace(source, brace)]
        body = re.sub(r"^__device__\s+static\s+", "", body)
        body = re.sub(r"\b" + name + r"\b", "ncc_dev_" + name, body)
        body = re.sub(r"\br9_scan\b", "ncc_dev_r9_scan", body)
        body = re.sub(r"\br9_min\(", "ncc_dev_r9_min(", body)
        body = re.sub(r"\br9_max\(", "ncc_dev_r9_max(", body)
        body = re.sub(r"\br9_or\(", "ncc_ptx_atomic_or_u32(", body)
        body = body.replace("R9Scratch&sh", "unsigned*sh")
        for index, field in enumerate(("reserved", "bad", "present", "possible")):
            body = body.replace("sh." + field, f"sh[{index}]")
        body = body.replace("sh={0,0,0,0}", "{sh[0]=0;sh[1]=0;sh[2]=0;sh[3]=0;}")
        body = body.replace(
            "const int regs[21]={8,9,20,21,3,6,7,12,13,14,15,22,23,24,25,26,27,28,29,30,31};",
            "",
        ).replace("regs[ri]", "ncc_dev_r9_reg(ri)")
        if name == "r9_scan":
            body = body.replace("I* ncc_dev_r9_scan", "void ncc_dev_r9_scan")
            body = body.replace("{for(I d=1;", "{int flip=0;for(I d=1;")
            body = body.replace("a=b;b=t;", "a=b;b=t;flip=1-flip;")
            body = body.replace("return a;", "if(flip){for(I j=s+tid;j<e;j+=stride)b[j]=a[j];__syncthreads();}")
        else:
            body = body.replace("I*suf=ncc_dev_r9_scan(", "I*suf=a;ncc_dev_r9_scan(")
            # The scan copies its result to a, so the suffix view must use a.
            body = body.replace("ncc_dev_r9_scan(a,b,s,e,tid,stride,true,true);",
                                "ncc_dev_r9_scan(a,b,s,e,tid,stride,true,true);")
            body = re.sub(r"(pre|suf)=ncc_dev_r9_scan\(([^;]+)\);",
                          lambda m: f"ncc_dev_r9_scan({m[2]});{m[1]}=a;", body)
        helpers.append(re.sub(r"\bINF\b", "9223372036854775807LL", device_types(body)))
    regs = [8,9,20,21,3,6,7,12,13,14,15,22,23,24,25,26,27,28,29,30,31]
    expr = str(regs[-1])
    for i in reversed(range(len(regs)-1)):
        expr = f"ri=={i}?{regs[i]}:({expr})"
    return ["long long ncc_dev_r9_min(long long a,long long b){return a<b?a:b;}",
            "long long ncc_dev_r9_max(long long a,long long b){return a>b?a:b;}",
            "int ncc_dev_r9_reg(int ri){return " + expr + ";}"] + helpers


def lower_cooperative_kernel(body):
    return (body.replace("R9Scratch*scratch", "unsigned*scratch")
            .replace("r9_block(", "ncc_dev_r9_block(")
            .replace("scratch[k]", "scratch+4*k")
            .replace("true", "1").replace("false", "0"))


def end_brace(text, start):
    depth = 1
    for i in range(start + 1, len(text)):
        depth += (text[i] == "{") - (text[i] == "}")
        if not depth:
            return i + 1
    raise ValueError("Unterminated kernel")


def config_parts(config):
    depth, split = 0, []
    start = 0
    for i, c in enumerate(config):
        depth += (c in "([{") - (c in ")]}")
        if c == "," and depth == 0:
            split.append(config[start:i].strip())
            start = i + 1
    split.append(config[start:].strip())
    if len(split) != 2:
        raise ValueError("Only default-stream two-argument launches supported: " + config)
    return split


def replace_launches(text, name):
    launch = re.compile(r"\b" + re.escape(name) + r"\s*<<<(.*?)>>>\s*\(", re.S)
    def replace(match):
        grid, block = config_parts(match[1])
        return f"NCC_NATIVE_LAUNCH({name}, ({grid}), ({block}), "
    return launch.subn(replace, text)


def extract(text, names, constants, external_launches=False, helper_calls=None, root=None):
    kernels, lowered = [], {}
    for name in names:
        pat = re.compile(r"__global__\s+(?:static\s+)?void\s+" + re.escape(name) + r"\s*\(")
        matches = list(pat.finditer(text))
        if len(matches) != 1:
            raise ValueError("Expected exactly one kernel " + name)
        m = matches[0]
        brace = text.index("{", m.end())
        end = end_brace(text, brace)
        body = text[m.start():end]
        if name == "r9_run_block":
            body = lower_cooperative_kernel(body)
        body = inline_stage_helpers(body, name, root)
        body = re.sub(r"__global__\s+(?:static\s+)?void\s+" + re.escape(name),
                      "__global__ void ncc_native_" + name, body, count=1)
        body = rename_helpers(device_types(body))
        if helper_calls:
            body = expand_helper_calls(body, helper_calls)
        if name in ("collect_calls", "capacity_gate", "stage_write", "stage_commit", "r20_region_flags", "g15_refs", "r20_region_diff", "r20_fixed_check"):
            body, host, addresses, templates = lower_aggregates(body)
            lowered[name] = host, addresses, templates
        body = re.sub(r"\bg15_inc\(", "ncc_dev_g15_inc(", body)
        body = re.sub(r"\bINF\b", "9223372036854775807LL", body)
        body = re.sub(r"\bbool\b", "int", body)
        body = re.sub(r"\b(?:true|false)\b", lambda m: "1" if m[0] == "true" else "0", body)
        body = re.sub(r"\batomicOr\s*\(", "ncc_ptx_atomic_or_u32(", body)
        atomic = "ncc_ptx_atomic_add_u32(" if name in ("collect_calls", "stage_commit") else "ncc_ptx_atomic_add_u64("
        body = re.sub(r"\batomicAdd\s*\(", atomic, body)
        body = re.sub(r"\bisfinite\((\w+)\)",
                      r"((ncc_ptx_as_u32(\1)&0x7f800000u)!=0x7f800000u)", body)
        body = body.replace("FLT_MAX", "3.402823466e38f")
        body = re.sub(r"__shared__ int (\w+\[\d+\]),(\w+\[\d+\]);",
                      r"__shared__ int \1;__shared__ int \2;", body)
        for key, value in constants.items():
            body = re.sub(r"\b" + key + r"\b", str(value), body)
        kernels.append(body)
        text = text[:m.start()] + text[end:]
        text, count = replace_launches(text, name)
        if not count and not external_launches:
            raise ValueError("No host launch for " + name)
    return kernels, '#include "runtime/gpu/native_ptx/launch.cuh"\n' + text, lowered


def replace_additional_kernels(host, names):
    """Keep the original host launch arguments and remove the CUDA definitions."""
    for name in names:
        pat = re.compile(r"__global__\s+(?:static\s+)?void\s+" + re.escape(name) + r"\s*\(")
        matches = list(pat.finditer(host))
        if len(matches) != 1:
            raise ValueError("Expected one additional kernel " + name)
        m = matches[0]
        brace = host.index("{", m.end())
        host = host[:m.start()] + host[end_brace(host, brace):]
        host, count = replace_launches(host, name)
        if not count and name != "g15_infer":
            raise ValueError("Missing additional launch " + name)
    return host


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=Path)
    p.add_argument("--out", required=True, type=Path)
    a = p.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    all_kernels = []
    signatures = []
    model = (a.root / "compiler/middleend/r20_live/model.cuh").read_text(encoding="utf-8-sig")
    size = re.search(r"\bS\s*=\s*(\d+)", model)
    if not size:
        raise ValueError("Missing R20 selector size")
    ops = (a.root / "b3/ops.h").read_text(encoding="utf-8-sig")
    call = re.search(r"(?m)^#define\s+OP_call\s+(\d+)", ops)
    if not call:
        raise ValueError("Missing OP_call")
    constants = {"S": int(size[1]), "OP_call": int(call[1])}
    aggregate_code, helper_calls = aggregate_helpers(a.root)
    for group, (path, names) in MODULES.items():
        kernels, host, lowered = extract((a.root / path).read_text(encoding="utf-8-sig"), names, constants,
                                     group in ("model", "r20"), helper_calls, a.root)
        if group == "r20":
            host = replace_additional_kernels(host, ("packed_features",))
            host = host.replace('#include "feature.h"', '')
            host = host.replace('#include "model.cuh"', '#include "model_host.cuh"')
            for name in ("locator_decision", "selector_decision"):
                host, count = replace_launches(host, name)
                if not count:
                    raise ValueError("Missing R20 model launch " + name)
        if group == "branch":
            host = replace_additional_kernels(host, ("g15_infer", "g15b_infer", "g15b_imm_infer"))
        if group == "address":
            host = replace_additional_kernels(host, ("ncc_g4b16c_kernel",))
        if group == "model":
            old = "NCC_NATIVE_LAUNCH(biasrelu, ((H*n+255)/256), (256), h,m.b1,H,n);"
            new = "if(ncc_launch_biasrelu((H*n+255)/256,256,h,m.b1,H,n))return CUBLAS_STATUS_EXECUTION_FAILED;"
            if old not in host:
                raise ValueError("Unexpected biasrelu launch")
            host = host.replace(old, new)
        if group == "r9":
            host += '\n#include <stddef.h>\nstatic_assert(sizeof(R9Scratch)==4*sizeof(unsigned) && offsetof(R9Scratch,possible)==3*sizeof(unsigned), "R9 scratch ABI changed");\n'
        if group == "r20":
            host += ('\n#include <stddef.h>\n'
                     'static_assert(sizeof(R20IPlan)==56*sizeof(long long) && '
                     'offsetof(R20IPlan,src)==5*sizeof(long long) && '
                     'offsetof(R20IPlan,a)==22*sizeof(long long), "R20 plan ABI changed");\n')
        all_kernels.extend(kernels)
        for kernel in kernels:
            match = re.match(r"__global__ void ncc_native_(\w+)\((.*?)\)\{", kernel, re.S)
            if not match:
                raise ValueError("Unsupported kernel signature: " + kernel[:100])
            name, params = match.groups()
            declarations = [part.strip() for part in params.split(",")]
            # The host signature can contain one aggregate for many PTX arguments.
            native_declarations = declarations.copy()
            templates = []
            addresses = None
            if name in lowered:
                declarations, addresses, templates = lowered[name]
            if name == "r9_run_block":
                declarations = [decl.replace("unsigned*scratch", "void*scratch") for decl in declarations]
            reserved = {re.search(r"(\w+)$", decl)[1] for decl in declarations}
            def local_name(stem):
                while stem in reserved:
                    stem += "_"
                reserved.add(stem)
                return stem
            grid_name = local_name("ncc_grid")
            block_name = local_name("ncc_block")
            args_name = local_name("ncc_args")
            args = []
            wide = []
            if addresses is not None and len(addresses) != len(native_declarations):
                raise ValueError("Lowered ABI length mismatch: " + name)
            for index, decl in enumerate(native_declarations):
                field = re.search(r"(\w+)$", decl)
                if not field:
                    raise ValueError("Unsupported parameter " + decl)
                arg = field[1]
                if addresses and addresses[index]:
                    args.append(addresses[index])
                    continue
                # PTX widens scalar 8/16-bit parameters to 32 bits.
                if "*" not in decl and re.search(r"\b(?:char|short)\b", decl):
                    wide_name = local_name("ncc_wide_" + arg)
                    wide.append(f"    unsigned int {wide_name} = (unsigned int){arg};")
                    args.append("&" + wide_name)
                else:
                    args.append("&" + arg)
            # Kernel parameters may themselves be named grid or block.
            template = "template<" + ", ".join("typename " + t for t in templates) + ">\n" if templates else ""
            signatures.append(
                template + f"inline int ncc_launch_{name}(unsigned {grid_name}, unsigned {block_name}, "
                + ", ".join(declarations) + ") {\n" + "\n".join(wide)
                + f"\n    void *{args_name}[] = {{ " + ", ".join(args) + " };"
                + f'\n    return ncc_native_launch("ncc_native_{name}", {grid_name}, {block_name}, {args_name});\n}}\n')
        filename = "model_host.cuh" if group == "model" else group + "_host.cu"
        (a.out / filename).write_text(host, encoding="utf-8", newline="\n")
    g15_helper = "void ncc_dev_g15_inc(unsigned*p,long long v,long long n){if(v>=0&&v<n)ncc_ptx_atomic_add_u32(p+v,1u);}"
    (a.out / "device_batch.cu").write_text("\n\n".join(allocator_cooperative(a.root) + [g15_helper] + aggregate_code + extract_helpers(a.root) + all_kernels) + "\n", encoding="ascii", newline="\n")
    (a.out / "native_launch_wrappers.cuh").write_text(
        "// Generated typed launch wrappers.\n" + "\n".join(signatures), encoding="ascii", newline="\n")
    (a.out / "inventory.json").write_text(json.dumps(
        {g: list(names) for g, (_, names) in MODULES.items()}, indent=2) + "\n")


if __name__ == "__main__":
    main()
