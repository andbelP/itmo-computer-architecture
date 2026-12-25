module cpu(
    input clk,
    input reset,

    output reg [12:0] A1,
    inout[15:0] D1,
    inout[3:0]C1,

    output reg finish
);

reg D1_DRIVER=0;
reg C1_DRIVER=0;

reg[15:0] CURR_D1;
reg[3:0] CURR_C1;

assign D1 = D1_DRIVER ? CURR_D1 : 'z;
assign C1 = C1_DRIVER ? CURR_C1 : 'z;

`define M 64
`define N 60
`define K 32

`define A_START_IND 18'h128
`define B_START_IND `A_START_IND + `M*`K
`define C_START_IND `B_START_IND + 2*`K*`N

`define C1_NOP 0
`define C1_INVALIDATE 1
`define C1_READ_8 2
`define C1_WRITE_8 3
`define C1_READ_16 4
`define C1_WRITE_16 5
`define C1_READ_32 6
`define C1_WRITE_32 7
`define C1_RESPONSE 8

enum {STATE_DEFAULT, STATE_SEND_CMD, STATE_SEND_OFFSET, STATE_FINISH, STATE_SEND_TAGINDEX, STATE_DROP_BUS, STATE_WAIT_RESPONSE, STATE_INCREMENT, STATE_CMD} state;

integer y;
integer x;
integer k;

integer stage;

reg[17:0] address;

always @(posedge clk) begin

    if(reset) begin
        state<=STATE_DEFAULT;
        y<=0;
        x<=0;
        k<=0;
        address<=0;
        C1_DRIVER<=0;
        D1_DRIVER<=0;
        finish<=0;
        stage<=0;
    end
    else begin

        case(state) 

            STATE_DEFAULT: begin
                state<=STATE_SEND_CMD;
                stage<=0;
            end

            STATE_SEND_CMD: begin
                C1_DRIVER<=0;
                D1_DRIVER<=0;

                if(y==`M) begin
                    state<=STATE_FINISH;
                end else begin
                    if(stage==0) begin
                        CURR_C1<=`C1_READ_8;
                        address<=`A_START_IND+`K*y+k;
                    end
                    else if(stage==1) begin
                        CURR_C1<=`C1_READ_16;
                        address<=`B_START_IND+2*(k*`N+x);
                    end
                    else if(stage==2) begin
                        CURR_C1<=`C1_WRITE_32;
                        address<=`C_START_IND+4*(y*`N+x);
                    end
                    state<=STATE_SEND_TAGINDEX;
                end
            end

            STATE_FINISH: begin
                finish<=1;
            end

            STATE_SEND_TAGINDEX: begin
                A1<=address[17:5];
                if(stage==2)begin
                    CURR_D1<=0;
                    D1_DRIVER<=1;
                end
                C1_DRIVER<=1;

                state<=STATE_SEND_OFFSET;
            end

            STATE_SEND_OFFSET: begin
                A1<=address[4:0];
                state<=STATE_DROP_BUS;
            end

            STATE_DROP_BUS: begin
                D1_DRIVER<=0;
                C1_DRIVER<=0;
                state<=STATE_WAIT_RESPONSE;
            end

            STATE_WAIT_RESPONSE: begin
                if(C1==`C1_RESPONSE) begin
                    state <= STATE_INCREMENT;
                end
            end

            STATE_INCREMENT: begin 
                if(stage==0)begin
                    stage<=1;
                end
                else if(stage==1) begin
                    if(k==`K-1) begin
                        k<=0;
                        stage<=2;
                    end else begin
                        k<=k+1;
                        stage<=0;
                    end
                end
                else begin
                    stage<=0;

                    if(x== `N -1) begin
                        x<=0;
                        y<= y+1;
                    end
                    else
                        x<=x+1;
                end
                state<=STATE_SEND_CMD;
            end

        endcase


    end

end


endmodule