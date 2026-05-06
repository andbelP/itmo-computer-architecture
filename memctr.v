

module ctrmem(
    input clk,
    input reset,
    input[12:0] A2,
    inout[15:0] D2,
    inout[1:0] C2
);

`define C2_NOP 0
`define C2_READ 1
`define C2_WRITE 2
`define C2_RESPONSE 3

`define CACHE_LINE_SIZE 32

assign D2 = D2_DRIVER == 1 ? CURR_D2 : 'z;
assign C2 = C2_DRIVER == 1 ? CURR_C2 : 'z;
reg D2_DRIVER=1;
reg C2_DRIVER=1;

reg[15:0] CURR_D2;
reg[1:0] CURR_C2 = `C2_NOP;

enum {STATE_DEFAULT, STATE_READ, STATE_WRITE} state;

integer cnt;

always @(posedge clk) begin
    if(reset) begin
        state<=STATE_DEFAULT;
        D2_DRIVER<=0;
        C2_DRIVER<=0;
        cnt=0;
    end
    else begin
        case(state)
        
            STATE_DEFAULT: begin
                state<=STATE_DEFAULT;
                D2_DRIVER<=0;
                C2_DRIVER<=0;
                cnt=0;
                if(C2==`C2_READ) begin
                    state<=STATE_READ;
                end
                else if(C2==`C2_WRITE) begin
                    state<=STATE_WRITE;
                end
            end

            STATE_READ: begin

                C2_DRIVER<=1;
                D2_DRIVER<=1;
                CURR_D2<=0;
                CURR_C2<=`C2_RESPONSE;
                cnt=cnt+1;

                if(2*cnt == `CACHE_LINE_SIZE) begin
                    state<=STATE_DEFAULT;
                end

            end

            STATE_WRITE: begin
                C2_DRIVER<=0;
                D2_DRIVER<=0;

                cnt=cnt+1;

                if(2*cnt == `CACHE_LINE_SIZE) begin
                    state<=STATE_DEFAULT;
                end
            end

        endcase
    end
end



endmodule