/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* A disk of the module's own, in memory: it keeps the sums a disk with protection keeps, answers when it is asked (polling), holds what it's given until it is told to go on, forgets to answer, has slots for keys, and changes how many queues it has. The tests build it, the programs of init/deep use it as /dev/deepa. Ours. */
#include "inner.h"
#include <linux/blk-mq.h>
#include <linux/blk-integrity.h>
#include <linux/bio-integrity.h>
#include <linux/blk-crypto-profile.h>
#include <linux/hdreg.h>
#include <linux/seq_file.h>
enum { BYTES = 16 << 20, SUMMED = 1, POLLED = 2, KEYED = 4, FORGETS = 8, MANY = 16, SPLIT = 32 };
static u8 *store_, *meta_; static struct gendisk *disk; static struct blk_mq_tag_set set; static struct blk_crypto_profile prof; static int kind, holding, major; static atomic_t asked, polled, forgot, keys, busy_; static DEFINE_SPINLOCK(lk); static LIST_HEAD(pending); static u8 slot_key[4][64];
struct own_rq { struct list_head l; };
static blk_status_t work(struct request *rq) {
  loff_t at = blk_rq_pos(rq) << 9; struct req_iterator it; struct bio_vec v; if (at + blk_rq_bytes(rq) > BYTES) return BLK_STS_IOERR;
  switch (req_op(rq)) { case REQ_OP_FLUSH: return BLK_STS_OK; case REQ_OP_DISCARD: memset(store_ + at, 0xee, blk_rq_bytes(rq)); return BLK_STS_OK; case REQ_OP_WRITE_ZEROES: memset(store_ + at, 0, blk_rq_bytes(rq)); return BLK_STS_OK; case REQ_OP_READ: case REQ_OP_WRITE: break; default: return BLK_STS_NOTSUPP; }
  if (at == 6 << 20 && !(kind & KEYED) && !rq_data_dir(rq)) return BLK_STS_MEDIUM; u8 x = 0;
#ifdef CONFIG_BLK_INLINE_ENCRYPTION
  if (rq->crypt_ctx && rq->crypt_keyslot) { unsigned s = blk_crypto_keyslot_index(rq->crypt_keyslot); x = slot_key[s & 3][5] ^ (u8)rq->crypt_ctx->bc_dun[0]; }
#endif
  rq_for_each_segment(v, rq, it) { u8 *p = bvec_kmap_local(&v); for (unsigned i = 0; i < v.bv_len; i++) if (rq_data_dir(rq)) store_[at + i] = p[i] ^ x; else p[i] = store_[at + i] ^ x; kunmap_local(p); at += v.bv_len; }
  if ((kind & SUMMED) && blk_integrity_rq(rq)) { u64 m = blk_rq_pos(rq) * 8; struct bio *b; __rq_for_each_bio(b, rq) { struct bio_integrity_payload *q = bio_integrity(b); struct bvec_iter bi; struct bio_vec w; if (!q) continue; bip_for_each_vec(w, q, bi) { u8 *p = bvec_kmap_local(&w); if (rq_data_dir(rq)) memcpy(meta_ + m, p, w.bv_len); else memcpy(p, meta_ + m, w.bv_len); kunmap_local(p); m += w.bv_len; } } }
  return BLK_STS_OK; }
static void answered(struct request *rq) { blk_mq_end_request(rq, work(rq)); }
static blk_status_t queue(struct blk_mq_hw_ctx *h, const struct blk_mq_queue_data *d) {
  struct request *rq = d->rq; unsigned long f; if (holding) { atomic_inc(&busy_); return BLK_STS_DEV_RESOURCE; } atomic_inc(&asked); blk_mq_start_request(rq);
  if ((kind & FORGETS) && blk_rq_pos(rq) == 2048 && atomic_read(&forgot) < 2) { atomic_inc(&forgot); return BLK_STS_OK; }
  if (h->type == HCTX_TYPE_POLL) { spin_lock_irqsave(&lk, f); list_add_tail(&((struct own_rq *)blk_mq_rq_to_pdu(rq))->l, &pending); spin_unlock_irqrestore(&lk, f); return BLK_STS_OK; }
  if ((kind & MANY) && !blk_should_fake_timeout(rq->q)) { blk_mq_complete_request(rq); return BLK_STS_OK; } answered(rq); return BLK_STS_OK; }
static int look(struct blk_mq_hw_ctx *h, struct io_comp_batch *c) { int n = 0; unsigned long f; struct own_rq *r; for (;;) { spin_lock_irqsave(&lk, f); r = list_first_entry_or_null(&pending, struct own_rq, l); if (r) list_del(&r->l); spin_unlock_irqrestore(&lk, f); if (!r) break; answered(blk_mq_rq_from_pdu(r)); atomic_inc(&polled); n++; } return n; }
static enum blk_eh_timer_return late(struct request *rq) { if (atomic_read(&forgot) == 1) { atomic_inc(&forgot); return BLK_EH_RESET_TIMER; } blk_mq_end_request(rq, BLK_STS_TIMEOUT); return BLK_EH_DONE; }
static void maps_(struct blk_mq_tag_set *s) { unsigned n = 0; for (int i = 0; i < s->nr_maps; i++) { struct blk_mq_queue_map *m = &s->map[i]; m->nr_queues = i == HCTX_TYPE_READ ? 0 : 1; m->queue_offset = n; if (m->nr_queues) blk_mq_map_queues(m); n += m->nr_queues; } }
static void shown_(struct seq_file *m, struct request *rq) { seq_puts(m, ", ours"); } static bool is_busy(struct request_queue *q) { return holding; }
static struct blk_mq_ops plain_ops = { .queue_rq = queue, .complete = answered, .timeout = late, .show_rq = shown_, .busy = is_busy }, poll_ops = { .queue_rq = queue, .complete = answered, .poll = look, .map_queues = maps_ };
static int put_key(struct blk_crypto_profile *p, const struct blk_crypto_key *k, unsigned s) { atomic_inc(&keys); memcpy(slot_key[s & 3], k->bytes, 64); return 0; } static int away(struct blk_crypto_profile *p, const struct blk_crypto_key *k, unsigned s) { atomic_add(100, &keys); memset(slot_key[s & 3], 0, 64); return 0; }
static const struct block_device_operations fops = { .owner = THIS_MODULE };
static void gone(void) { if (!disk) { o("none\n"); return; } holding = 0; blk_mq_run_hw_queues(disk->queue, false); del_gendisk(disk); put_disk(disk); blk_mq_free_tag_set(&set); if (kind & KEYED) blk_crypto_profile_destroy(&prof); vfree(store_); vfree(meta_); disk = NULL; if (major) unregister_blkdev(major, "deep"); o("away: asked %d, polled %d, forgot %d, keys %d\n", atomic_read(&asked) > 0, atomic_read(&polled), atomic_read(&forgot), atomic_read(&keys)); }
static void made(int k, int csum) {
  if (disk) gone(); kind = k; holding = 0; atomic_set(&asked, 0); atomic_set(&polled, 0); atomic_set(&forgot, 0); atomic_set(&keys, 0); store_ = vzalloc(BYTES); meta_ = vmalloc(BYTES >> 6); if (!store_ || !meta_) return; memset(meta_, 0xff, BYTES >> 6); fill(store_, BYTES, 77); major = register_blkdev(0, "deep");
  memset(&set, 0, sizeof set); set.ops = k & POLLED ? &poll_ops : &plain_ops; set.nr_hw_queues = k & POLLED ? 2 : k & MANY ? 2 : 1; set.nr_maps = k & POLLED ? 3 : 1; set.queue_depth = 16; set.reserved_tags = 1; set.numa_node = NUMA_NO_NODE; set.cmd_size = sizeof(struct own_rq); set.timeout = k & FORGETS ? HZ / 2 : 0; int r = blk_mq_alloc_tag_set(&set); o("tags %d ", r); if (r) return;
  struct queue_limits lim = { .logical_block_size = 512, .physical_block_size = 4096, .max_hw_sectors = 256, .max_segments = 16, .max_hw_discard_sectors = 1024, .discard_granularity = 4096, .max_write_zeroes_sectors = 512, .features = BLK_FEAT_WRITE_CACHE | BLK_FEAT_FUA | (k & POLLED ? BLK_FEAT_POLL : 0) | BLK_FEAT_ATOMIC_WRITES, .atomic_write_hw_max = 65536, .atomic_write_hw_unit_min = 4096, .atomic_write_hw_unit_max = 65536 }; if (k & SUMMED) lim.integrity = (struct blk_integrity){ .csum_type = csum, .metadata_size = 8, .pi_tuple_size = 8, .interval_exp = 9, .flags = BLK_INTEGRITY_REF_TAG }, lim.max_integrity_segments = 16;
  disk = blk_mq_alloc_disk(&set, &lim, NULL); if (IS_ERR(disk)) { o("no disk %ld\n", PTR_ERR(disk)); disk = NULL; return; } disk->major = major; disk->first_minor = 0; disk->minors = 16; disk->fops = &fops; strscpy(disk->disk_name, "deepa", 32); set_capacity(disk, BYTES >> 9);
  if (k & KEYED) { o("slots %d ", blk_crypto_profile_init(&prof, 4)); prof.ll_ops = (struct blk_crypto_ll_ops){ .keyslot_program = put_key, .keyslot_evict = away }; prof.max_dun_bytes_supported = 8; prof.key_types_supported = BLK_CRYPTO_KEY_TYPE_RAW; prof.modes_supported[BLK_ENCRYPTION_MODE_AES_256_XTS] = 4096 | 512; prof.dev = here; o("registered %d ", blk_crypto_register(&prof, disk->queue)); }
  if (k & SPLIT) { struct blk_independent_access_ranges *a = disk_alloc_independent_access_ranges(disk, 2); if (a) { a->ia_range[0].nr_sectors = a->ia_range[1].sector = a->ia_range[1].nr_sectors = BYTES >> 10; disk_set_independent_access_ranges(disk, a); } }
  o("added %d\n", device_add_disk(here, disk, NULL)); }
T(disk0) { made(0, 0); } T(disksum) { made(SUMMED | SPLIT, BLK_INTEGRITY_CSUM_CRC); } T(diskip) { made(SUMMED, BLK_INTEGRITY_CSUM_IP); } T(diskpoll) { made(POLLED, 0); } T(diskkeys) { made(KEYED, 0); } T(diskforgets) { made(FORGETS, 0); } T(diskmany) { made(MANY, 0); } T(diskgone) { gone(); }
T(hold) { holding = 1; atomic_set(&busy_, 0); o("held\n"); } T(let) { holding = 0; o("tried %d\n", atomic_read(&busy_) > 0); if (disk) blk_mq_run_hw_queues(disk->queue, true); }
T(spoil) { if (meta_) { meta_[8 * 100] ^= 1; o("a sum\n"); } if (store_) store_[512 * 200 + 7] ^= 1; }
static bool one_more(struct request *rq, void *d) { ++*(int *)d; return true; }
T(queues) { if (!disk) return; struct request_queue *q = disk->queue; o("%u ", set.nr_hw_queues); if (set.nr_maps == 1) { blk_mq_update_nr_hw_queues(&set, 1); o("%u ", set.nr_hw_queues); blk_mq_update_nr_hw_queues(&set, 2); o("%u ", set.nr_hw_queues); } int n = 0; blk_mq_tagset_busy_iter(&set, one_more, &n); o("%d %d ", n, blk_mq_queue_inflight(q)); blk_mq_tagset_wait_completed_request(&set); blk_mq_quiesce_queue_nowait(q); blk_mq_wait_quiesce_done(&set); o("%d ", blk_queue_quiesced(q)); blk_mq_unquiesce_queue(q); blk_mq_stop_hw_queues(q); blk_mq_start_stopped_hw_queues(q, false); blk_mq_stop_hw_queue(q->queue_hw_ctx[0]); blk_mq_start_hw_queue(q->queue_hw_ctx[0]); blk_mq_start_hw_queues(q); unsigned f = blk_mq_freeze_queue(q); o("%d ", q->mq_freeze_depth); blk_mq_unfreeze_queue(q, f); blk_mq_quiesce_tagset(&set); blk_mq_unquiesce_tagset(&set); blk_set_queue_depth(q, 9); o("%d\n", q->queue_depth);
  /* a request of the driver's own, by either way */
  for (int i = 0; i < 2; i++) { struct request *rq = i ? blk_mq_alloc_request_hctx(q, REQ_OP_DRV_IN, BLK_MQ_REQ_NOWAIT | BLK_MQ_REQ_RESERVED, 0) : blk_mq_alloc_request(q, REQ_OP_DRV_OUT, 0); o("%d ", PTR_ERR_OR_ZERO(rq)); if (IS_ERR(rq)) continue; void *b = kzalloc(4096, GFP_KERNEL); o("%d ", blk_rq_map_kern(rq, b, 4096, GFP_KERNEL)); o("%d %u ", blk_rq_is_poll(rq), blk_rq_bytes(rq)); blk_status_t s = blk_execute_rq(rq, false); o("%d %s ", blk_status_to_errno(s), blk_op_str(req_op(rq))); blk_mq_free_request(rq); kfree(b); } o("\n"); }
