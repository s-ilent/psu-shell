"""Exercise actual pacing adapter, shared policy, observers and batch telemetry."""
import _repo  # Shared tool import paths
from pathlib import Path
import subprocess,tempfile,sys,json
from inspect_build import PE
# Reuse the turbo wrapper harness without running its old main.
s=Path('tests/test_turbo.py').read_text();exec(s[:s.index("main=r'''")])
main=r'''
static unsigned before_count,after_count,policy_calls;static int bad;
static TimingEvent saved;
static TimingTick policy(TimingTick native,int turbo,void *ctx){HOST_CHECK(ctx==(void*)7);policy_calls++;return bad==1?0:bad==2?~0ULL:bad==3?native+1:turbo?native/8:native/2;}
static void observer(const TimingEvent *e,void *ctx){
 HOST_CHECK(ctx==(void*)9);HOST_CHECK(interval_storage==e->native_interval);HOST_CHECK(e->frequency==frequency_storage);HOST_CHECK(!timing_subscribe(observer,0));HOST_CHECK(!timing_register_policy(policy,0));
 if(e->event==TIMING_BEFORE_PACE){before_count++;HOST_CHECK(before_count==after_count+1);HOST_CHECK(e->previous_counter==e->current_counter);saved=*e;}
 else {after_count++;HOST_CHECK(e->event==TIMING_AFTER_PACE&&before_count==after_count);HOST_CHECK(e->sequence==saved.sequence&&e->native_interval==saved.native_interval&&e->selected_interval==saved.selected_interval&&e->turbo_requested==saved.turbo_requested);HOST_CHECK(e->current_counter-e->previous_counter==observed);}
}
int main(void){
 available=1;focus=window;held=(short)0x8000;
 HOST_CHECK(!timing_register_policy(0,0));HOST_CHECK(timing_register_policy(policy,(void*)7));HOST_CHECK(!timing_register_policy(policy,0));
 HOST_CHECK(!timing_subscribe(0,0));HOST_CHECK(timing_subscribe(observer,(void*)9));HOST_CHECK(!timing_subscribe(observer,(void*)9));HOST_CHECK(timing_subscribe(timing_log_event,0));
 for(unsigned i=0;i<1000;i++){
  interval_storage=80000+i*8;enabled=16;hook_turbo_pacer();HOST_CHECK(observed==interval_storage/2&&!saved.turbo_requested);
  enabled=20;hook_turbo_pacer();HOST_CHECK(observed==interval_storage/8&&saved.turbo_requested);
  focus=(void*)2;hook_turbo_pacer();HOST_CHECK(observed==interval_storage/2&&!saved.turbo_requested);focus=window;
  bad=1;hook_turbo_pacer();HOST_CHECK(observed==interval_storage);bad=2;hook_turbo_pacer();HOST_CHECK(observed==interval_storage);bad=0;
  enabled=4;hook_turbo_pacer();HOST_CHECK(observed==interval_storage/4); /* no custom policy or observers when disabled */
 }
 HOST_CHECK(calls==6000&&before_count==5000&&after_count==5000&&policy_calls==5000);
 HOST_CHECK(timing_sequence==5000&&timing_diagnostic_batch.calls>0);
 bad=3;HOST_CHECK(timing_select(100,0)==100);bad=0;HOST_CHECK(timing_select(0,1)==0&&timing_select(~0ULL,1)==~0ULL);
 TimingBatch b={0};TimingEvent e={0};e.event=TIMING_AFTER_PACE;e.frequency=10000000;
 for(unsigned i=0;i<120;i++){e.previous_counter=i*100;e.current_counter=(i+1)*100;e.turbo_requested=i%2;HOST_CHECK(timing_batch_add(&b,&e)==(i==119));}
 HOST_CHECK(b.calls==120&&b.advanced==120&&b.turbo_requests==60&&b.last-b.first==12000);
 e.previous_counter=e.current_counter=12000;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==1&&b.advanced==0);
 e.previous_counter=12000;e.current_counter=11999;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==0);
 e.previous_counter=10;e.current_counter=11;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==1);
 e.previous_counter=15;e.current_counter=16;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==1&&b.first==15);
 e.frequency=20;e.previous_counter=16;e.current_counter=17;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==1&&b.frequency==20);
 e.frequency=0;HOST_CHECK(!timing_batch_add(&b,&e)&&b.calls==0);
 puts("6000 native pacing calls; 10000 ordered observer events; policy isolation and batch discontinuity checks PASS");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 # s was replaced by the imported harness source in exec.
 (p/'test.c').write_text(head+s+main)
 subprocess.run(['cc','-O1','-g','-fsanitize=address,undefined','-fno-pie','-no-pie',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
rows=json.loads(Path('evidence/timing-aoti-offline.json').read_text())['sites']
assert len(rows)==7
for path in sys.argv[1:]:
 p=PE(path)
 for r in rows:assert p.read(int(r['va'],16),r['length'])==bytes.fromhex(r['original_hex']),r['name']
print(f'{len(rows)} timing signature records, {len(sys.argv)-1} executable comparisons PASS')
