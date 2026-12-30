// Candidate decoder for linear, non-sRGB A8R8G8B8 mask sampling.
// Count and response-family assignments are per-texture layout metadata.
// Not wired into the active legacy lighting shader yet.
float3 MaterialRangeWeights(float sampleValue, float count) {
    float v=saturate(sampleValue)*255.0;
    if(count==1) return float3(v/255.0,0,0);
    if(count==2) return saturate(float3(min(v/128.0,(255.0-v)/127.0),(v-128.0)/127.0,0));
    if(count==3) return saturate(float3(min(v,170.0-v),min(v-85.0,255.0-v),v-170.0)/85.0);
    return 0;
}
