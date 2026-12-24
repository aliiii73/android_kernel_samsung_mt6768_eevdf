/*
 * Copyright (C) 2019 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */


#if !defined(_PERF_TRACKER_TRACE_H) || defined(TRACE_HEADER_MULTI_READ)
#define _PERF_TRACKER_TRACE_H

#include <linux/tracepoint.h>

#undef TRACE_SYSTEM
#define TRACE_SYSTEM perf_tracker
#define TRACE_INCLUDE_FILE perf_tracker_trace

TRACE_EVENT(fuel_gauge,
	TP_PROTO(
		int cur,
		int volt
	),

	TP_ARGS(cur, volt),

	TP_STRUCT__entry(
		__field(int, cur)
		__field(int, volt)
	),

	TP_fast_assign(
		__entry->cur = cur;
		__entry->volt = volt;
	),

	TP_printk("cur=%d, vol=%d",
		__entry->cur,
		__entry->volt
	)
);

TRACE_EVENT(perf_index_gpu,
	TP_PROTO(u32 *gpu_data, u32 lens),
	TP_ARGS(gpu_data, lens),
	TP_STRUCT__entry(
		__dynamic_array(u32, gpu_data, lens)
		__field(u32, lens)
	),
	TP_fast_assign(
		memcpy(__get_dynamic_array(gpu_data), gpu_data,
			lens * sizeof(u32));
		__entry->lens = lens;
	),
	TP_printk("data=%s", __print_array(__get_dynamic_array(gpu_data),
		__entry->lens, sizeof(u32)))
);

TRACE_EVENT(perf_index_sbin,
	TP_PROTO(u32 *raw_data, u32 lens),
	TP_ARGS(raw_data, lens),
	TP_STRUCT__entry(
		__dynamic_array(u32, raw_data, lens)
		__field(u32, lens)
	),
	TP_fast_assign(
		memcpy(__get_dynamic_array(raw_data), raw_data,
			lens * sizeof(u32));
		__entry->lens = lens;
	),
	TP_printk("data=%s", __print_array(__get_dynamic_array(raw_data),
		__entry->lens, sizeof(u32)))
);

TRACE_EVENT(socket_packet,

	TP_PROTO(
		unsigned long sk_uid,
		int proto,
		int dport,
		int sport,
		int saddr,
		int len,
		int copied,
		int seq),

	TP_ARGS(sk_uid, proto, dport, sport, saddr, len, copied, seq),

	TP_STRUCT__entry(
		__field(unsigned long, sk_uid)
		__field(int, proto)
		__field(int, dport)
		__field(int, sport)
		__field(int, saddr)
		__field(int, len)
		__field(int, copied)
		__field(int, seq)
	),

	TP_fast_assign(
		__entry->sk_uid = sk_uid;
		__entry->proto = proto;
		__entry->dport = dport;
		__entry->sport = sport;
		__entry->saddr = saddr;
		__entry->len = len;
		__entry->copied = copied;
		__entry->seq = seq;
	),

	TP_printk(
	"uid=%ld proto=%d dport=%d sport=%d addr=0x%x len=%d seq=0x%x copied=%d",
		__entry->sk_uid, __entry->proto, __entry->dport,
		__entry->sport, __entry->saddr, __entry->len,
		__entry->seq, __entry->copied)
);

TRACE_EVENT(tcp_rtt,

	TP_PROTO(
		unsigned long uid,
		int dport,
		int sport,
		int family,
		int daddr,
		long rtt),

	TP_ARGS(uid, dport, sport, family, daddr, rtt),

	TP_STRUCT__entry(
		__field(unsigned long, uid)
		__field(int, dport)
		__field(int, sport)
		__field(int, family)
		__field(int, daddr)
		__field(long, rtt)
	),

	TP_fast_assign(
		__entry->uid = uid;
		__entry->dport = dport;
		__entry->sport = sport;
		__entry->family = family;
		__entry->daddr = daddr;
		__entry->rtt = rtt;
	),

	TP_printk("uid=%ld dport=%d sport=%d family=%d daddr=%x RTT=%lu",
		__entry->uid, __entry->dport, __entry->sport,
		__entry->family, __entry->daddr, __entry->rtt)
);

TRACE_EVENT(perf_index_l,
	TP_PROTO(
		long free_mem, long avail_mem,
		int io_wl, int io_req_r, int io_all_r,
		int io_reqsz_r, int io_reqc_r,
		int io_req_w, int io_all_w,
		int io_reqsz_w, int io_reqc_w,
		u64 io_duration, int io_queue_depth, int io_top,
		int *stall
	),
	TP_ARGS(free_mem, avail_mem, io_wl, io_req_r, io_all_r,
		io_reqsz_r, io_reqc_r, io_req_w, io_all_w,
		io_reqsz_w, io_reqc_w, io_duration, io_queue_depth,
		io_top, stall),
	TP_STRUCT__entry(
		__field(long, free_mem)
		__field(long, avail_mem)
		__field(int, io_wl)
		__field(int, io_req_r)
		__field(int, io_all_r)
		__field(int, io_reqsz_r)
		__field(int, io_reqc_r)
		__field(int, io_req_w)
		__field(int, io_all_w)
		__field(int, io_reqsz_w)
		__field(int, io_reqc_w)
		__field(u64, io_duration)
		__field(int, io_queue_depth)
		__field(int, io_top)
		__array(int, stall, 8)
	),
	TP_fast_assign(
		__entry->free_mem = free_mem;
		__entry->avail_mem = avail_mem;
		__entry->io_wl = io_wl;
		__entry->io_req_r = io_req_r;
		__entry->io_all_r = io_all_r;
		__entry->io_reqsz_r = io_reqsz_r;
		__entry->io_reqc_r = io_reqc_r;
		__entry->io_req_w = io_req_w;
		__entry->io_all_w = io_all_w;
		__entry->io_reqsz_w = io_reqsz_w;
		__entry->io_reqc_w = io_reqc_w;
		__entry->io_duration = io_duration;
		__entry->io_queue_depth = io_queue_depth;
		__entry->io_top = io_top;
		memcpy(__entry->stall, stall, sizeof(int) * 8);
	),
	TP_printk("free=%ld avail=%ld io=%d|%d|%d|%d|%d|%d|%d|%d|%d|%llu|%d|%d stall=%s",
		__entry->free_mem, __entry->avail_mem,
		__entry->io_wl, __entry->io_req_r, __entry->io_all_r,
		__entry->io_reqsz_r, __entry->io_reqc_r,
		__entry->io_req_w, __entry->io_all_w,
		__entry->io_reqsz_w, __entry->io_reqc_w,
		(unsigned long long)__entry->io_duration,
		__entry->io_queue_depth, __entry->io_top,
		__print_array(__entry->stall, 8, sizeof(int)))
);

#endif /*_PERF_TRACKER_TRACE_H */

#undef TRACE_INCLUDE_PATH
#define TRACE_INCLUDE_PATH .
#undef TRACE_INCLUDE_FILE
#define TRACE_INCLUDE_FILE perf_tracker_trace
/* This part must be outside protection */
#include <trace/define_trace.h>
