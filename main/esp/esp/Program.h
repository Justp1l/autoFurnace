#include <>
class Program{
    public:
        int _furnaceId; 
        String _programStart;
        String _programEnd;
        unsigned int _programTemperature, _programTime;

        Program(int id, String startTime,  unsigned int programTemperature, unsigned int programTime) : 
            _furnaceId(id), _programTemperature(programTemperature), _programTime(programTime) {}
    private:

}