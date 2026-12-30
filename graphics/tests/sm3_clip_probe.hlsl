float4 ClipPositive(float4 c:COLOR0):COLOR0 {clip(c.a-.5);return c;}
float4 ClipNegative(float4 c:COLOR0):COLOR0 {clip(c.a-.999999);return c;}
float4 ClipVector(float4 c:COLOR0):COLOR0 {clip(float4(c.a-.5,c.a-.5,c.a-.5,c.a-.5));return c;}
float4 ClipConditional(float4 c:COLOR0):COLOR0 {if(c.a>1)clip(c.a-.999999);return c;}
