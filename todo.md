Setup with SDL that we interpret the keys as the cosmac did?

COSMAC layout
1	2	3	C
4	5	6	D
7	8	9	E
A	0	B	F

Keyboard layout
1	2	3	4
Q	W	E	R
A	S	D	F
Z	X	C	V

next opcode on the corax tests list: 0xF*** and 0xE***

fix to something like
class ChippyEight {
public:
    void step();                            
    void tickTimers();                      
    void setKey(uint8_t key, bool pressed); 
    const auto& getBackBuffer() const;
private:
    // functions named by spec and removing the merges probably
};

FX0A: don't loop in the opcode like rn, do a pseudo interrupt instead?
store a vx pointer, then next frame prior to the cycle loop do the state checks (pressed -> released) and clear the pointer
