`default_nettype none

// Empty top module

module top (
  // I/O ports
  input  logic hz100, reset,
  input  logic [20:0] pb,
  output logic [7:0] left, right,
         ss7, ss6, ss5, ss4, ss3, ss2, ss1, ss0,
  output logic red, green, blue,

  // UART ports
  output logic [7:0] txdata,
  input  logic [7:0] rxdata,
  output logic txclk, rxclk,
  input  logic txready, rxready
);

  security_system system1 (
    .CLK(hz100),
    .nRST(~reset),
    .open_LED(green),
    .armed_LED(blue),
    .alert_LED(red),
    .digit(pb[9:0]),
    .armed(pb[10]),
    .disarm(pb[11])

  );
  
endmodule

module security_system (
    input logic CLK, nRST,
    input logic [9:0] digit,
    input logic armed,
    input logic disarm,
    output logic armed_LED,
    output logic open_LED,
    output logic alert_LED

);

typedef enum logic [2:0] {
    IDLE,
    ARM,
    DIGIT1,
    DIGIT2,
    DIGIT3,
    DIGIT4,
    ALERT911
} state_t;

state_t state, next;
logic enable_counter;
logic timeout; 
logic [3:0] correctKey;
logic validity;
logic prev_press;
logic press[1:0];
logic new_press;

security_counter #(
  .ROLLOVER(10'd1000)
) digit_state_counter (
    .CLK(CLK),
    .n_rst(nRST),
    .enable(enable_counter),
    .timeout(timeout)
);

digit_verification correctDigit(
    .digit(digit),
    .correctKey(correctKey),
    .validity(validity)
);

assign press[0] = |digit;

always_ff @(posedge CLK, negedge nRST) begin
        if(!nRST) begin
            state <= IDLE;
            prev_press <= 1'b0;
        end else begin
            state <= next;
            press[1] <= press[0];
            prev_press <= press[1];
        end
    end
    
    
assign enable_counter = (state == DIGIT1) || (state == DIGIT2) || (state == DIGIT3) || (state == DIGIT4);


assign new_press = press[1] && !prev_press;

always_comb begin
    next = state;
    alert_LED = 1'b0;
    case(state)
        IDLE:
            if (armed) begin
                next = ARM;
            end else begin
                next = IDLE;   
            end
        ARM:
            if (disarm) begin
                next = DIGIT1;
            end else begin
                next = ARM; 
            end
        DIGIT1:
            if (timeout) begin //time counter 
                next = ALERT911;
            end else begin 
                if (new_press) begin
                    if (validity) begin
                        next = DIGIT2;
                    end
                    else begin
                        next = DIGIT1;
                    end
                end
            end
        DIGIT2:
          if (timeout) begin
              next = ALERT911;
          end else begin
            if (new_press) begin
                if (validity) begin
                    next = DIGIT3;
                end else begin
                    next = DIGIT1;
                end
            end
          end 
        DIGIT3:
          if(timeout) begin
              next = ALERT911;
          end else begin
            if (new_press) begin    
                if (validity) begin
                    next = DIGIT4;
                end else begin
                    next = DIGIT1;
                end
            end
          end
        DIGIT4:
          if (timeout) begin
              next = ALERT911;
          end else begin
            if (new_press) begin
                if (validity) begin
                    next = IDLE;
                end else begin
                    next = DIGIT1;
                end
            end
          end
        ALERT911: begin
            alert_LED = 1'b1;
            next = ALERT911; 
        end
        default: 
            next = IDLE;
    endcase
end

always_comb begin //the code to unlock is 7 7 9 2
    casez (state)
        DIGIT1:
            correctKey = 4'd7;
        DIGIT2: 
            correctKey = 4'd7;
        DIGIT3:
            correctKey = 4'd9;
        DIGIT4:
            correctKey = 4'd2;
        default: 
            correctKey = 4'd0;
    endcase

end

assign armed_LED = (state == ARM) || (state == DIGIT1) || (state == DIGIT2) || (state == DIGIT3) || (state == DIGIT4) || (state == ALERT911);
assign open_LED  = (state == IDLE);
    
endmodule

module security_counter #(
  parameter ROLLOVER = 10'd1000
)(
    input logic CLK, n_rst,
    input logic enable,
    output logic timeout
);
logic [9:0] count;

always_ff @(posedge CLK, negedge n_rst) begin
    if(!n_rst) begin 
        count <= 10'd0;
    end
    else if (!enable) begin
        count <= 10'd0;
    end 
    else begin
        count <= count + 10'd1;
    end 
end

assign timeout = (count >= ROLLOVER);

endmodule

module digit_verification (
    input logic [9:0] digit,
    input logic [3:0] correctKey,
    output logic validity
);
    always_comb begin 
        case(correctKey)
            4'd0: validity = (digit == 10'b0000000001);
            4'd1: validity = (digit == 10'b0000000010);
            4'd2: validity = (digit == 10'b0000000100);
            4'd3: validity = (digit == 10'b0000001000);
            4'd4: validity = (digit == 10'b0000010000);
            4'd5: validity = (digit == 10'b0000100000);
            4'd6: validity = (digit == 10'b0001000000);
            4'd7: validity = (digit == 10'b0010000000);
            4'd8: validity = (digit == 10'b0100000000);
            4'd9: validity = (digit == 10'b1000000000);
            default: validity = 1'd0;
        endcase
    end
    
endmodule

