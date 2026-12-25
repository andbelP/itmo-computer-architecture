module lrucache(
    input clk,
    input reset,
    input[12:0] A1,
    inout[15:0] D1,
    inout[3:0] C1,
    inout[15:0] D2,
    inout[1:0] C2,
    output reg[12:0] A2
);

`define TAG_LEN 8
`define CACHE_SET_COUNT 32
`define CACHE_WAY 4
`define MEMORY_SIZE 256 * 1024

`define ADDRESS_LEN 18 // 2^18=256*1024
// 18 бит на адрес, значит на  len(index)+len(offset) остается 10 бит.
`define INDEX_LEN 5 // set_cnt=32=2^5 => 5 бит выделяем для index
`define OFFSET_LEN `ADDRESS_LEN-`INDEX_LEN-`TAG_LEN // 18-5-8 = 5
`define CACHE_LINE_SIZE 32 // байта. т.к. для offset выделено 5 бит => размер линии кэша =32 (адреса кэш линий кратны размеру кэш линии). 
`define CACHE_SIZE `CACHE_WAY * `CACHE_SET_COUNT * `CACHE_LINE_SIZE // очев
`define CACHE_LINE_COUNT (`CACHE_WAY * `CACHE_SET_COUNT)


reg [7:0] data [`CACHE_SET_COUNT-1 : 0]
             [`CACHE_WAY-1 : 0]
             [`CACHE_LINE_SIZE-1 : 0];

reg is_valid [`CACHE_SET_COUNT-1 : 0][`CACHE_WAY - 1 : 0];
reg is_dirty [`CACHE_SET_COUNT-1 : 0][`CACHE_WAY - 1 : 0];

reg [`TAG_LEN-1 :0] tags [`CACHE_SET_COUNT-1 : 0][`CACHE_WAY-1 : 0];


integer hits_cnt;
integer requests_cnt;



`define C1_NOP 0
`define C1_INVALIDATE 1
`define C1_READ_8 2
`define C1_WRITE_8 3
`define C1_READ_16 4
`define C1_WRITE_16 5
`define C1_READ_32 6
`define C1_WRITE_32 7
`define C1_RESPONSE 8

`define C2_NOP 0
`define C2_READ 1
`define C2_WRITE 2
`define C2_RESPONSE 3

reg D1_DRIVER=0;
reg D2_DRIVER=1;
reg C1_DRIVER=0;
reg C2_DRIVER=1;

reg[15:0] CURR_D1;
reg[15:0] CURR_D2;
reg[3:0] CURR_C1 = `C1_NOP;
reg[1:0] CURR_C2 = `C2_NOP;


assign D1 = D1_DRIVER == 1 ? CURR_D1 : 'z;
assign D2 = D2_DRIVER == 1 ? CURR_D2 : 'z;
assign C1 = C1_DRIVER == 1 ? CURR_C1 : 'z;
assign C2 = C2_DRIVER == 1 ? CURR_C2 : 'z;

enum {STATE_DEFAULT, STATE_READOFFSET, STATE_PROCESS, STATE_MISS, STATE_RESPONSE, STATE_RESPONSE_READOTHERBITS32, STATE_DROP_BUS, STATE_WAIT_DATA, STATE_READ_DATA_FROM_MEMORY, STATE_GET_OLDEST_WAY, STATE_WRITE_DIRTY_LINE_TO_MEM, STATE_GET_NEW_LINE_FROM_MEM, STATE_WRITE_DATA_TO_MEM, STATE_FINISH_WRITING_TO_MEM} state;
integer a;
integer b;
integer c;

integer way;
reg[`TAG_LEN-1 : 0] tag;
reg[`INDEX_LEN-1 : 0] index;
reg[`OFFSET_LEN-1 : 0] offset;
reg[3:0] C1_SAVED;

reg[31:0] given_data;

reg update_enable = 0;
reg[4:0] lru_index;
reg[1:0] lru_way;
wire[1:0] oldest_way;


lru lru_module(
    .clk(clk),
    .reset(reset),
    .update_enable(update_enable),
    .index(lru_index),
    .way(lru_way),
    .oldest_way(oldest_way)
);

integer cache_line_writing_index;
   
always @(posedge clk) begin
    
    if(reset) begin
        for(a = 0; a < `CACHE_SET_COUNT; a=a+1) begin
            for(b = 0; b < `CACHE_WAY;b=b+1) begin
                tags[a][b] <= 0;
                is_dirty[a][b] <= 0;
                is_valid[a][b] <= 0;
            end
        end

        D1_DRIVER <= 0;
        D2_DRIVER <= 1;
        C1_DRIVER <= 0;
        C2_DRIVER <= 1;

        state <= STATE_DEFAULT;  
        requests_cnt <= 0;
        hits_cnt <= 0;
    end
    else begin

        case(state)

            STATE_DEFAULT: begin
                 
                if(C1 != `C1_NOP && C1 != `C1_RESPONSE && C1 !== 4'bz) begin
                    tag <= A1[`INDEX_LEN+`TAG_LEN-1 : `INDEX_LEN];
                    index <= A1[`INDEX_LEN-1 : 0];
                    state <= STATE_READOFFSET;
                    requests_cnt <= requests_cnt+1;
                    C1_SAVED <= C1;
                    given_data[15:0] <= D1;
                end
                
                D1_DRIVER <= 0;
                D2_DRIVER <= 1;
                C1_DRIVER <= 0;
                C2_DRIVER <= 1;

                CURR_C1 <= `C1_NOP;
                CURR_C2 <= `C2_NOP;

            end

            STATE_READOFFSET: begin
                offset <= A1[`OFFSET_LEN-1 : 0];
                state <= STATE_PROCESS;
                given_data[31:16] <= D1;
            end

            STATE_PROCESS: begin
                way = -1;
                for(a = 0; a < `CACHE_WAY; a = a + 1) begin
                    if(tags[index][a] == tag && is_valid[index][a]==1)begin
                        way = a;
                    end
                end
                if(way == -1)begin
                    state <= STATE_MISS;
                    lru_index <= index;
                    update_enable <= 0;
                end
                else begin
                    state <= STATE_RESPONSE;
                    hits_cnt <= hits_cnt + 1;
                    lru_index <= index;
                    lru_way <= way;
                    update_enable <= 1;
                end
            end

            STATE_MISS: begin
                way = -1;
                for(a = 0; a < `CACHE_WAY; a = a + 1) begin
                    if(!(is_valid[index][a]==1))begin
                        way = a;
                    end
                end
                if(way!=-1) begin
                    A2 <= {tag,index};
                    CURR_C2 <= `C2_READ;
                    C2_DRIVER <= 1;
                    D2_DRIVER <= 0;
                    cache_line_writing_index <= 0;
                    state <= STATE_DROP_BUS;
                end else begin
                    update_enable <= 0;
                    lru_index <= index;
                    state <= STATE_GET_OLDEST_WAY;
                end
                
            end

            STATE_GET_OLDEST_WAY: begin
                way = oldest_way;
                if(is_dirty[index][way]) begin
                    state <= STATE_WRITE_DIRTY_LINE_TO_MEM;
                end
                else begin
                    state <= STATE_GET_NEW_LINE_FROM_MEM;
                    update_enable <= 1;
                    lru_way <= way;
                end
            end

            STATE_WRITE_DIRTY_LINE_TO_MEM: begin
                A2 <= {tags[index][way],index};
                CURR_C2 <= `C2_WRITE;
                cache_line_writing_index = 0;
                CURR_D2[7:0] <= data[index][way][cache_line_writing_index*2];
                CURR_D2[15:8] <= data[index][way][cache_line_writing_index*2+1];
                cache_line_writing_index <= 1;
                C2_DRIVER <= 1;
                D2_DRIVER <= 1;
                state <= STATE_WRITE_DATA_TO_MEM;
            end

            STATE_WRITE_DATA_TO_MEM: begin
                CURR_D2[7:0] <= data[index][way][cache_line_writing_index*2];
                CURR_D2[15:8] <= data[index][way][cache_line_writing_index*2+1];
                cache_line_writing_index = cache_line_writing_index+1;

                if(cache_line_writing_index*2 == `CACHE_LINE_SIZE) begin
                    state <= STATE_FINISH_WRITING_TO_MEM;
                end
            end

            STATE_FINISH_WRITING_TO_MEM: begin
                CURR_C2 <= `C2_NOP;
                state <= STATE_GET_NEW_LINE_FROM_MEM;
                update_enable <= 1;
                lru_way <= way;
            end

            STATE_GET_NEW_LINE_FROM_MEM: begin
                update_enable <= 0;
                A2 <= {tag,index};
                CURR_C2 <= `C2_READ;
                C2_DRIVER <= 1;
                D2_DRIVER <= 0;
                cache_line_writing_index <= 0;
                state <= STATE_DROP_BUS;
            end

            STATE_DROP_BUS: begin
                CURR_C2 <= `C2_NOP;
                D2_DRIVER <= 0;
                C2_DRIVER <= 0;
                state <= STATE_WAIT_DATA;
            end

            STATE_WAIT_DATA: begin
                if(C2 == `C2_RESPONSE) begin
                    state <= STATE_READ_DATA_FROM_MEMORY;
                    data[index][way][0] <= D2[7:0];
                    data[index][way][1] <= D2[15:8];
                    cache_line_writing_index <= 1;
                end
            end

            STATE_READ_DATA_FROM_MEMORY: begin
                data[index][way][cache_line_writing_index*2] <= D2[7:0];
                data[index][way][(cache_line_writing_index*2) +1] <= D2[15:8];

                cache_line_writing_index = cache_line_writing_index+1;

                if(cache_line_writing_index * 2 == `CACHE_LINE_SIZE) begin
                    state <= STATE_RESPONSE;
                    tags[index][way] <= tag;
                    is_valid[index][way] <= 1;
                    is_dirty[index][way] <= 0;
                    lru_index<=index;
                    lru_way<=way;
                    update_enable<=1;
                end

            end

            STATE_RESPONSE: begin
                update_enable <= 0;

                CURR_C1 <= `C1_RESPONSE;
                C1_DRIVER <= 1;

                if(C1_SAVED == `C1_READ_8) begin
                    CURR_D1 <= data[index][way][offset];
                    state <= STATE_DEFAULT;
                    D1_DRIVER <= 1;
                end
                else if(C1_SAVED == `C1_READ_16) begin
                    CURR_D1 <= {data[index][way][offset+1], data[index][way][offset]};
                    state <= STATE_DEFAULT;
                    D1_DRIVER <= 1;
                end
                else if(C1_SAVED == `C1_READ_32) begin
                    CURR_D1 <= {data[index][way][offset+1], data[index][way][offset]};
                    state <= STATE_RESPONSE_READOTHERBITS32;
                    D1_DRIVER <= 1;
                end
                else if(C1_SAVED == `C1_WRITE_8) begin
                    data[index][way][offset] <= given_data[7:0];
                    is_dirty[index][way] <= 1;
                    state <= STATE_DEFAULT;
                end
                else if(C1_SAVED == `C1_WRITE_16) begin
                    data[index][way][offset] <= given_data[7:0];
                    data[index][way][offset+1] <= given_data[15:8];
                    is_dirty[index][way] <= 1;
                    state <= STATE_DEFAULT;
                end
                else if(C1_SAVED == `C1_WRITE_32) begin
                    data[index][way][offset] <= given_data[7:0];
                    data[index][way][offset+1] <= given_data[15:8];
                    data[index][way][offset+2] <= given_data[23:16];
                    data[index][way][offset+3] <= given_data[31:24];
                    is_dirty[index][way] <= 1;
                    state <= STATE_DEFAULT;
                end

            end

            STATE_RESPONSE_READOTHERBITS32: begin
                CURR_D1 <= {data[index][way][offset+3], data[index][way][offset+2]};
                state <= STATE_DEFAULT;
                D1_DRIVER <= 1;
            end

        endcase

        

    end


end



endmodule