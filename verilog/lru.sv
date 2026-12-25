module lru(
    input clk,
    input reset,
    input update_enable,

    input [4:0] index,
    input[1:0] way,

    output reg[1:0] oldest_way
);

`define CACHE_SET_COUNT 32
`define CACHE_WAY 4

integer old_array[`CACHE_SET_COUNT-1 : 0][`CACHE_WAY-1 : 0];

integer i;
integer j;

integer oldest_way_ind=0;
integer oldest_way_age=old_array[index][0];

integer curr_age;
always @(posedge clk) begin



    if(reset) begin
        for(i = 0; i < `CACHE_SET_COUNT; i = i + 1)begin
            old_array[i][0]=0;
            old_array[i][1]=1;
            old_array[i][2]=2;
            old_array[i][3]=3;
        end
    end
    else begin
        if(update_enable) begin
            curr_age=old_array[index][way];
            for(i = 0; i < 4; i = i + 1)begin
                if(i == way)begin
                    old_array[index][i]=0;
                end else if(old_array[index][i]<curr_age) begin
                    old_array[index][i]=old_array[index][i]+1;
                end
            end
        end
        else begin
            oldest_way_ind=0;
            oldest_way_age=old_array[index][0];

            for(i = 0; i < 4; i = i + 1) begin
                if(old_array[index][i] > oldest_way_age) begin
                    oldest_way_age=old_array[index][i];
                    oldest_way_ind=i;
                end
            end
            oldest_way=oldest_way_ind;
        end
    end

end

    

endmodule