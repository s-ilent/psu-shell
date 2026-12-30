/* Only setup failures can fall back to baseline. A failed DrawIndexedPrimitive
 * may have touched native attachments; never issue it a second time. Preserve
 * ordering and complete every packet exactly once, including failure receipts. */
static int fw_run_suffix(u32 first,u32 end,int ao,void*ctx){
    int ok=1;
    for(u32 i=first;i<end;i++)if(fw_is_pending(ctx,i)){
        if(ao&&fw_apply(ctx,i)&&fw_bind_ao(ctx,i)){
            if(fw_draw(ctx,i)){fw_complete(ctx,i,1);continue;}
            fw_complete(ctx,i,-1);ok=0;ao=0;continue;
        }
        ao=0;
        if(fw_apply(ctx,i)&&fw_draw(ctx,i))fw_complete(ctx,i,0);
        else {fw_complete(ctx,i,-1);ok=0;}
    }
    return ok;
}
