
struct PS_IN
{
    float4 posH : SV_POSITION;
};

float4 PS(PS_IN pin) : SV_TARGET
{
    return float4(1, 1, 1, 1);

}
