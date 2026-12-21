using StereoKit;

class DocVec : ITest
{
	static bool TestDistance()
	{
		/// :CodeSample: Vec3.Distance
		/// ### Distance between two points
		/// 
		/// Distance does use a Sqrt call, so only use it if you definitely
		/// need the actual distance. Otherwise, consider DistanceSq.
		Vec3  pointA   = new Vec3(3,2,5);
		Vec3  pointB   = new Vec3(3,2,8);
		float distance = Vec3.Distance(pointA, pointB);
		/// :End:

		Log.Info($"Distance: {distance}, expected 3");
		return distance == 3;
	}

	static bool TestDistanceSq()
	{
		/// :CodeSample: Vec3.DistanceSq
		Vec3 pointA = new Vec3(3, 2, 5);
		Vec3 pointB = new Vec3(3, 2, 8);

		float distanceSquared = Vec3.DistanceSq(pointA, pointB);
		if (distanceSquared < 4*4) { 
			Log.Info("Distance is less than 4");
		}
		/// :End:

		Log.Info($"DistanceSq: {distanceSquared}, expected 9");
		return distanceSquared == 9;
	}

	static bool TestAngles()
	{
		/// :CodeSample: Vec2.Angle
		Vec2 point = new Vec2(1, 0);
		float angle0 = point.Angle();

		point = new Vec2(0, 1);
		float angle90 = point.Angle();

		point = new Vec2(-1, 0);
		float angle180 = point.Angle();

		point = new Vec2(0, -1);
		float angle270 = point.Angle();
		/// :End:

		point = new Vec2(2.75f, 2.75f);
		float angle45 = point.Angle();

		Log.Info($"Angles 0 == {angle0}, Angles 45 == {angle45}, 90 == {angle90}, 180 == {angle180}, 270 == {angle270}");
		return angle0 == 0 && angle90 == 90 && angle180 == 180 && angle270 == 270;
	}

	static bool TestAngleBetween()
	{
		/// :CodeSample: Vec2.AngleBetween
		Vec2 directionA = new Vec2( 1, 1);
		Vec2 directionB = new Vec2(-1, 1);
		float angle90 = Vec2.AngleBetween(directionA, directionB);

		directionA = new Vec2(1, 1);
		directionB = new Vec2(0,-2);
		float angleNegative135 = Vec2.AngleBetween(directionA, directionB);
		/// :End:

		directionA = new Vec2(1, 1);
		directionB = new Vec2(0, 1);
		float angle45 = Vec2.AngleBetween(directionA, directionB);

		Log.Info($"AngleBetween 45 == {angle45}, 90 == {angle90}, -135 == {angleNegative135}");
		return angle45 == 45 && angle90 == 90 && angleNegative135 == -135;
	}

	static bool TestUnits()
	{
		/// :CodeSample: U U.cm U.mm Units Units.deg2rad Units.m2cm
		/// ### Writing sizes with units
		/// StereoKit works in meters, so `U` is a little shorthand for
		/// writing other units in a way that reads nicely. `Units` has the
		/// conversion constants for going the other way, and for angles!
		float buttonSize  = 4     * U.cm;           // 0.04 meters
		float lineWidth   = 2     * U.mm;           // 0.002 meters
		float radians     = 90    * Units.deg2rad;  // About 1.5708
		float centimeters = 0.25f * Units.m2cm;     // 25
		/// :End:

		Log.Info($"Units: {buttonSize} {lineWidth} {radians} {centimeters}");
		return System.Math.Abs(buttonSize  - 0.04f      ) < 0.0001f
			&& System.Math.Abs(lineWidth   - 0.002f     ) < 0.0001f
			&& System.Math.Abs(radians     - SKMath.Pi/2) < 0.0001f
			&& System.Math.Abs(centimeters - 25         ) < 0.0001f;
	}

	public void Initialize()
	{
		Tests.Test(TestUnits);
		Tests.Test(TestDistance);
		Tests.Test(TestDistanceSq);
		Tests.Test(TestAngles);
		Tests.Test(TestAngleBetween);
	}

	public void Shutdown(){}

	public void Step(){}
}