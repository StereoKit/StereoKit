using System.Numerics;
using System.Runtime.CompilerServices;

namespace StereoKit
{
	/// <summary> Planes are really useful for collisions, intersections, and
	/// visibility testing!
	///
	/// This plane is stored using the ax + by + cz + d = 0 formula, where 
	/// the normal is a,b,c, and the d is, well, d. </summary>
	public unsafe struct Plane
	{
		/// <summary>The internal, wrapped System.Numerics type. This can be
		/// nice to have around so you can pass its fields as 'ref', which
		/// you can't do with properties. You won't often need this, as
		/// implicit conversions to System.Numerics types are also
		/// provided.</summary>
		public System.Numerics.Plane p;
		/// <summary>The direction the plane is facing. This isn't always
		/// normalized (`Plane.FromPoints` doesn't), so don't assume it's
		/// unit length.</summary>
		public Vec3 normal { get=>p.Normal; set=>p.Normal = value; }
		/// <summary>The d in ax + by + cz + d = 0, which is
		/// -Dot(normal, point) for any point on the plane. Note the sign!
		/// With a unit normal, this is the _negative_ of the plane's
		/// distance from the origin along its normal, so the plane passes
		/// through `normal * -d`.</summary>
		public float d { get=>p.D; set=>p.D = value; }

		/// <summary>Implicit conversion from the System.Numerics backing type.</summary>
		/// <param name="p">A System.Numerics plane.</param>
		/// <returns>Returns a copy of the given Plane.</returns>
		public static implicit operator Plane(System.Numerics.Plane p) => new Plane(p.Normal, p.D);
		/// <summary>Implicit conversion to the System.Numerics backing Plane
		/// type.</summary>
		/// <param name="p">The StereoKit Plane.</param>
		/// <returns>Returns a reference of the internal, wrapped Systems.Numerics type.</returns>
		public static implicit operator System.Numerics.Plane(Plane p) => p.p;

		/// <summary>Creates a Plane directly from the ax + by + cz + d = 0
		/// formula!</summary>
		/// <param name="normal">Direction the plane is facing. This is
		/// stored as-is, and isn't normalized.</param>
		/// <param name="d">The d in ax + by + cz + d = 0. With a unit
		/// normal, this is the _negative_ of the plane's distance from the
		/// origin along the normal, so a floor at y=1 facing up is
		/// `new Plane(Vec3.Up, -1)`.</param>
		public Plane(Vec3 normal, float d) 
			=> p = new System.Numerics.Plane(normal, d);
		/// <summary>Creates a plane from a normal, and any point on the plane!</summary>
		/// <param name="pointOnPlane">Any point directly on the surface of the plane.</param>
		/// <param name="planeNormal">Direction the plane is facing.</param>
		public Plane(Vec3 pointOnPlane, Vec3 planeNormal)
			=> p = new System.Numerics.Plane(planeNormal, -Vec3.Dot(pointOnPlane, planeNormal));
		/// <summary>Creates a plane from 3 points that are directly on that
		/// plane. The normal faces the side the points look clockwise from,
		/// which is the _back_ of a triangle with that winding, and it
		/// isn't normalized.</summary>
		/// <param name="pointOnPlane1">First point on the plane.</param>
		/// <param name="pointOnPlane2">Second point on the plane.</param>
		/// <param name="pointOnPlane3">Third point on the plane.</param>
		public Plane(Vec3 pointOnPlane1, Vec3 pointOnPlane2, Vec3 pointOnPlane3)
		{
			Vec3 dir1 = pointOnPlane2 - pointOnPlane1;
			Vec3 dir2 = pointOnPlane2 - pointOnPlane3;
			Vec3 normal = Vec3.Cross(dir1, dir2);
			p = new System.Numerics.Plane(normal, -Vec3.Dot(pointOnPlane2, normal));
		}

		/// <summary>Checks the intersection of a ray with this plane! The
		/// plane is two-sided, so a ray can hit it from either side.
		/// </summary>
		/// <param name="ray">Ray we're checking with, in the same coordinate
		/// space as the plane.</param>
		/// <param name="at">An out parameter that will hold the intersection
		/// point. This is always written, so only use it when this returns
		/// true. On a miss it's where the plane crosses the line _behind_
		/// the ray, and it's NaN or infinite for a ray parallel to the
		/// plane.</param>
		/// <returns>True if there's an intersection, false if not. Refer to
		/// the 'at' parameter for intersection information!</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Intersect(Ray ray, out Vec3 at)
			{ fixed (Vec3* p = &at) return NativeAPI.plane_ray_intersect(this, ray, p); }

		/// <summary>Checks the intersection of a line segment with this
		/// plane! This only hits if the plane is between the start and end
		/// points.</summary>
		/// <param name="lineStart">Start of the line, in the same coordinate
		/// space as the plane.</param>
		/// <param name="lineEnd">End of the line, in the same coordinate
		/// space as the plane.</param>
		/// <param name="at">An out parameter that will hold the intersection
		/// point. This is always written, so only use it when this returns
		/// true. On a miss it's where the plane crosses the infinite line
		/// through both points, and it's NaN or infinite for a line
		/// parallel to the plane.</param>
		/// <returns>True if there's an intersection, false if not. Refer to
		/// the 'at' parameter for intersection information!</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public bool Intersect(Vec3 lineStart, Vec3 lineEnd, out Vec3 at)
			{ fixed (Vec3* p = &at) return NativeAPI.plane_line_intersect(this, lineStart, lineEnd, p); }

		/// <summary>Finds the closest point on this plane to the given 
		/// point! This assumes the plane's normal is unit length, and
		/// gives the wrong point otherwise.</summary>
		/// <param name="to">The point you have that's not necessarily on the
		/// plane.</param>
		/// <returns>The point on the plane that's closest to the 'to'
		/// parameter.</returns>
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public Vec3 Closest(Vec3 to)
			=> NativeAPI.plane_point_closest(this, to);

		/// <summary>Creates a plane from a normal, and any point on the 
		/// plane!</summary>
		/// <param name="pointOnPlane">Any point directly on the surface of 
		/// the plane.</param>
		/// <param name="planeNormal">Direction the plane is facing.</param>
		/// <returns>A plane that contains pointOnPlane, and faces
		/// planeNormal.</returns>
		public static Plane FromPoint(Vec3 pointOnPlane, Vec3 planeNormal)
			=> new Plane(pointOnPlane, planeNormal);

		/// <summary>Creates a plane from 3 points that are directly on that
		/// plane. The normal faces the side the points look clockwise from,
		/// which is the _back_ of a triangle with that winding, and it
		/// isn't normalized.</summary>
		/// <param name="pointOnPlane1">First point on the plane.</param>
		/// <param name="pointOnPlane2">Second point on the plane.</param>
		/// <param name="pointOnPlane3">Third point on the plane.</param>
		/// <returns>A plane that contains all three points.</returns>
		public static Plane FromPoints(Vec3 pointOnPlane1, Vec3 pointOnPlane2, Vec3 pointOnPlane3)
			=> new Plane(pointOnPlane1, pointOnPlane2, pointOnPlane3);
	}
}
