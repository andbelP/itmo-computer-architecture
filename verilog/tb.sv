`include "cpu.sv"
`include "lrucache.sv"
`include "bplrucache.sv"
`include "lru.sv"
`include "bplru.sv"
`include "memctr.sv"

module testbench;

reg clk;
reg reset;

wire[12:0] A1_LRU;
wire[15:0] D1_LRU;
wire[3:0] C1_LRU;

wire[12:0] A2_LRU;
wire[15:0] D2_LRU;
wire[1:0] C2_LRU;

wire finish_LRU;

cpu cpu_emulator_lru(
    .clk(clk),
    .reset(reset),
    .A1(A1_LRU),
    .D1(D1_LRU),
    .C1(C1_LRU),
    .finish(finish_LRU)
);

lrucache lrucache_emulator(
    .clk(clk),
    .reset(reset),
    .A1(A1_LRU),
    .D1(D1_LRU),
    .C1(C1_LRU),
    .A2(A2_LRU),
    .D2(D2_LRU),
    .C2(C2_LRU)
);

ctrmem ctrmem_emulator_lru(
    .clk(clk),
    .reset(reset),
    .A2(A2_LRU),
    .D2(D2_LRU),
    .C2(C2_LRU)
);

wire[12:0] A1_bpLRU;
wire[15:0] D1_bpLRU;
wire[3:0] C1_bpLRU;

wire[12:0] A2_bpLRU;
wire[15:0] D2_bpLRU;
wire[1:0] C2_bpLRU;

wire finish_bpLRU;

cpu cpu_emulator_bplru(
    .clk(clk),
    .reset(reset),
    .A1(A1_bpLRU),
    .D1(D1_bpLRU),
    .C1(C1_bpLRU),
    .finish(finish_bpLRU)
);

bplrucache bplrucache_emulator(
    .clk(clk),
    .reset(reset),
    .A1(A1_bpLRU),
    .D1(D1_bpLRU),
    .C1(C1_bpLRU),
    .A2(A2_bpLRU),
    .D2(D2_bpLRU),
    .C2(C2_bpLRU)
);

ctrmem ctrmem_emulator_bplru(
    .clk(clk),
    .reset(reset),
    .A2(A2_bpLRU),
    .D2(D2_bpLRU),
    .C2(C2_bpLRU)
);

initial begin
    clk=0;
    reset = 1;

    #100;

    reset=0;
end

always begin
    #5
    clk=~clk;
end

always @(posedge clk) begin
    if(finish_bpLRU && finish_LRU) begin
        if(lrucache_emulator.requests_cnt>0 && bplrucache_emulator.requests_cnt > 0) begin
            $display("| replacement |  hitrate  |    hits    |  accesses  |\n| :---------- | --------: | ---------: | ----------: |\n| LRU         |  %3.4f%% | %10d | %10d |\n| bpLRU       |  %3.4f%% | %10d | %10d |\n", (100.0*lrucache_emulator.hits_cnt) / lrucache_emulator.requests_cnt, lrucache_emulator.hits_cnt, lrucache_emulator.requests_cnt, (100.0*bplrucache_emulator.hits_cnt) / bplrucache_emulator.requests_cnt, bplrucache_emulator.hits_cnt, bplrucache_emulator.requests_cnt);
        end

        else if(lrucache_emulator.requests_cnt>0 && bplrucache_emulator.requests_cnt == 0) begin
            $display("| replacement |  hitrate  |    hits    |  accesses  |\n| :---------- | --------: | ---------: | ----------: |\n| LRU         |  %3.4f%% | %10d | %10d |\n| bpLRU       |  nan%% | %10d | %10d |\n", (100.0*lrucache_emulator.hits_cnt) / lrucache_emulator.requests_cnt, lrucache_emulator.hits_cnt, lrucache_emulator.requests_cnt, bplrucache_emulator.hits_cnt, bplrucache_emulator.requests_cnt);
        end

        else if(lrucache_emulator.requests_cnt==0 && bplrucache_emulator.requests_cnt > 0) begin
            $display("| replacement |  hitrate  |    hits    |  accesses  |\n| :---------- | --------: | ---------: | ----------: |\n| LRU         |  nan%% | %10d | %10d |\n| bpLRU       |  %3.4f%% | %10d | %10d |\n", lrucache_emulator.hits_cnt, lrucache_emulator.requests_cnt, (100.0*bplrucache_emulator.hits_cnt) / bplrucache_emulator.requests_cnt, bplrucache_emulator.hits_cnt, bplrucache_emulator.requests_cnt);
        end

        else begin
            $display("| replacement |  hitrate  |    hits    |  accesses  |\n| :---------- | --------: | ---------: | ----------: |\n| LRU         |  nan%% | %10d | %10d |\n| bpLRU       |  nan%% | %10d | %10d |\n", lrucache_emulator.hits_cnt, lrucache_emulator.requests_cnt, bplrucache_emulator.hits_cnt, bplrucache_emulator.requests_cnt);
        end
        $finish;
    end

end

endmodule