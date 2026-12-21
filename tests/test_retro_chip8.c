#include "reaper/retro.h"
#include <assert.h>
#include <stdio.h>

static void test_execution_and_skip(void) {
    const uint8_t rom[] = {0x60u,0x02u,0x61u,0x03u,0x80u,0x14u,0x30u,0x05u,0x60u,0xFFu,0x12u,0x0Au};
    ReaperRetroMachine *m = reaper_retro_create(7u);
    ReaperRetroRunReport r; ReaperRetroDebugInfo d;
    assert(m != NULL);
    assert(reaper_retro_load_chip8(m,rom,sizeof(rom)) == REAPER_RETRO_OK);
    assert(reaper_retro_run_cycles(m,4u,&r) == REAPER_RETRO_OK);
    assert(r.instructions_executed == 4u);
    assert(reaper_retro_copy_debug_info(m,&d) == REAPER_RETRO_OK);
    assert(d.registers[0] == 5u && d.registers[15] == 0u);
    reaper_retro_destroy(m);
}

static void test_draw_collision(void) {
    const uint8_t rom[] = {0xA2u,0x0Cu,0x60u,0x00u,0x61u,0x00u,0xD0u,0x11u,0xD0u,0x11u,0x12u,0x0Au,0xF0u,0x00u};
    ReaperRetroMachine *m = reaper_retro_create(1u);
    ReaperRetroRunReport r; ReaperRetroDebugInfo d;
    uint8_t frame[REAPER_RETRO_CHIP8_PIXELS]; size_t written=0u;
    assert(m != NULL);
    assert(reaper_retro_load_chip8(m,rom,sizeof(rom)) == REAPER_RETRO_OK);
    assert(reaper_retro_run_cycles(m,4u,&r) == REAPER_RETRO_OK);
    assert(reaper_retro_copy_framebuffer(m,frame,sizeof(frame),&written) == REAPER_RETRO_OK);
    assert(written == REAPER_RETRO_CHIP8_PIXELS && frame[0] == 1u);
    assert(reaper_retro_run_cycles(m,1u,&r) == REAPER_RETRO_OK);
    assert(reaper_retro_copy_debug_info(m,&d) == REAPER_RETRO_OK && d.registers[15] == 1u);
    assert(reaper_retro_copy_framebuffer(m,frame,sizeof(frame),&written) == REAPER_RETRO_OK && frame[0] == 0u);
    reaper_retro_destroy(m);
}


static void test_key_wait_and_timers(void) {
    const uint8_t key_rom[]={0xF0u,0x0Au,0x60u,0x07u};
    const uint8_t timer_rom[]={0x61u,0x03u,0xF1u,0x15u,0xF1u,0x18u};
    ReaperRetroMachine *m=reaper_retro_create(4u);
    ReaperRetroRunReport r; ReaperRetroDebugInfo d;
    assert(m!=NULL);
    assert(reaper_retro_load_chip8(m,key_rom,sizeof(key_rom))==REAPER_RETRO_OK);
    assert(reaper_retro_run_cycles(m,2u,&r)==REAPER_RETRO_OK && r.waiting_for_key==1u);
    assert(reaper_retro_set_key(m,11u,1u)==REAPER_RETRO_OK);
    assert(reaper_retro_step(m,&r)==REAPER_RETRO_OK && r.instructions_executed==1u);
    assert(reaper_retro_copy_debug_info(m,&d)==REAPER_RETRO_OK && d.registers[0]==11u);
    assert(reaper_retro_set_key(m,11u,0u)==REAPER_RETRO_OK);
    assert(reaper_retro_load_chip8(m,timer_rom,sizeof(timer_rom))==REAPER_RETRO_OK);
    assert(reaper_retro_run_cycles(m,3u,&r)==REAPER_RETRO_OK);
    assert(reaper_retro_copy_debug_info(m,&d)==REAPER_RETRO_OK && d.delay_timer==3u && d.sound_timer==3u);
    assert(reaper_retro_advance_timers(m,2u)==REAPER_RETRO_OK);
    assert(reaper_retro_copy_debug_info(m,&d)==REAPER_RETRO_OK && d.delay_timer==1u && d.sound_timer==1u);
    assert(reaper_retro_advance_timers(m,1u)==REAPER_RETRO_OK);
    assert(reaper_retro_copy_debug_info(m,&d)==REAPER_RETRO_OK && d.delay_timer==0u && d.sound_timer==0u);
    reaper_retro_destroy(m);
}

static void test_stack_overflow(void) {
    const uint8_t call_self[]={0x22u,0x00u};
    ReaperRetroMachine *m=reaper_retro_create(5u);
    ReaperRetroRunReport r;
    assert(m!=NULL);
    assert(reaper_retro_load_chip8(m,call_self,sizeof(call_self))==REAPER_RETRO_OK);
    assert(reaper_retro_run_cycles(m,20u,&r)==REAPER_RETRO_E_STACK_OVERFLOW);
    assert(r.halted==1u && r.instructions_executed==16u);
    reaper_retro_destroy(m);
}

static void test_rejections(void) {
    const uint8_t odd[]={0x60u,0x01u,0x60u}, invalid[]={0x00u,0x00u};
    uint8_t big[REAPER_RETRO_CHIP8_MAX_ROM_SIZE+1u];
    ReaperRetroMachine *m=reaper_retro_create(3u); ReaperRetroRunReport r;
    assert(m != NULL);
    assert(reaper_retro_load_chip8(m,odd,sizeof(odd)) == REAPER_RETRO_E_ROM_FORMAT);
    assert(reaper_retro_load_chip8(m,big,sizeof(big)) == REAPER_RETRO_E_ROM_SIZE);
    assert(reaper_retro_load_chip8(m,invalid,sizeof(invalid)) == REAPER_RETRO_OK);
    assert(reaper_retro_step(m,&r) == REAPER_RETRO_E_INVALID_OPCODE);
    assert(r.halted == 1u && r.fault == REAPER_RETRO_E_INVALID_OPCODE);
    assert(reaper_retro_run_cycles(m,0u,&r) == REAPER_RETRO_E_ARGUMENT);
    assert(reaper_retro_set_key(m,16u,1u) == REAPER_RETRO_E_ARGUMENT);
    reaper_retro_destroy(m);
}

int main(void) {
    assert(reaper_retro_abi_version() == REAPER_RETRO_ABI_VERSION);
    test_execution_and_skip(); test_draw_collision(); test_key_wait_and_timers(); test_stack_overflow(); test_rejections();
    puts("Reaper Retro CHIP-8 native tests passed"); return 0;
}
