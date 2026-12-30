/* Baseline state block owns the original colour shader pair. The native AO
 * vertex variant and its projection are only bound in geometry/AO passes. */
static int rp_forward_vertex(void*d,const struct RPDraw*q){
    return !q->forward_vs||(GM(d,92,Gout)(d,q->forward_vs)>=0&&GM(d,94,GBConst)(d,190,q->forward_projection,1)>=0);
}
